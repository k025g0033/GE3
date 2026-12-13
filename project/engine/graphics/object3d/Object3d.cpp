#include "Object3d.h"
#include "Object3dCommon.h"
#include "DirectXCommon.h"
#include "TextureManager.h"
#include "WinApp.h"
#include "MathFunctions.h"
#include <cassert>
#include <cstring>
#include <fstream>
#include <sstream>

using namespace MathFunctions;

// 共通部へのポインタを記録して、資料の順番で各データを初期化する。
void Object3d::Initialize(Object3dCommon* object3dCommon) {
    assert(object3dCommon);
    assert(object3dCommon->GetDxCommon());
    assert(object3dCommon_ == nullptr);
    object3dCommon_ = object3dCommon;

    // モデル読み込み。06_03では資料と同じplane.objを使用する。
    modelData_ = LoadObjFile("Resources", "plane.obj");
    CreateVertexData();
    CreateMaterialData();
    CreateTransformationMatrixData();
    CreateDirectionalLightData();

    // MTLに記載された画像を一括管理へ登録する。
    auto* textureManager = TextureManager::GetInstance();
    textureManager->LoadTexture(modelData_.material.textureFilePath);
    // 描画中に文字列で検索しないよう、番号を記録しておく。
    modelData_.material.textureIndex =
        textureManager->GetTextureIndexByFilePath(modelData_.material.textureFilePath);
    Reset();
}

// 頂点データ作成。3Dモデルはインデックスを使わず頂点を並べて描画する。
void Object3d::CreateVertexData() {
    assert(!modelData_.vertices.empty());
    const size_t sizeInBytes = sizeof(VertexData) * modelData_.vertices.size();
    vertexResource_ = object3dCommon_->GetDxCommon()->CreateBufferResource(sizeInBytes);
    // 頂点バッファビューを設定する。
    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    vertexBufferView_.SizeInBytes = static_cast<UINT>(sizeInBytes);
    vertexBufferView_.StrideInBytes = sizeof(VertexData);
    // 頂点バッファへモデルの頂点データをコピーする。
    const HRESULT hr = vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));
    assert(SUCCEEDED(hr));
    std::memcpy(vertexData_, modelData_.vertices.data(), sizeInBytes);
}

// マテリアルデータ作成。
void Object3d::CreateMaterialData() {
    materialResource_ = object3dCommon_->GetDxCommon()->CreateBufferResource(sizeof(Material));
    const HRESULT hr = materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
    assert(SUCCEEDED(hr));
}

// 座標変換行列データ作成。
void Object3d::CreateTransformationMatrixData() {
    transformationResource_ = object3dCommon_->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));
    const HRESULT hr = transformationResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationData_));
    assert(SUCCEEDED(hr));
}

// 平行光源データ作成。光源のリソースもObject3d自身で保持する。
void Object3d::CreateDirectionalLightData() {
    directionalLightResource_ = object3dCommon_->GetDxCommon()->CreateBufferResource(sizeof(DirectionalLight));
    const HRESULT hr = directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData_));
    assert(SUCCEEDED(hr));
}

// 資料のTransform初期値と、各定数バッファの初期値を設定する。
void Object3d::Reset() {
    transform_ = {{1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
    cameraTransform_ = {{1.0f, 1.0f, 1.0f}, {0.3f, 0.0f, 0.0f}, {0.0f, 4.0f, -10.0f}};
    // マテリアルデータの初期値を書き込む。
    materialData_->color = {1.0f, 1.0f, 1.0f, 1.0f};
    materialData_->enableLighting = false;
    materialData_->uvTransform = MakeIdentity4x4();
    // 単位行列を書き込んでおく。
    transformationData_->WVP = MakeIdentity4x4();
    transformationData_->World = MakeIdentity4x4();
    // 平行光源のデフォルト値。
    directionalLightData_->color = {1.0f, 1.0f, 1.0f, 1.0f};
    directionalLightData_->direction = {0.0f, -1.0f, 0.0f};
    directionalLightData_->intensity = 1.0f;
}

// オブジェクトとカメラのTransformからWVPを計算する。
void Object3d::Update() {
    const Matrix4x4 worldMatrix = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
    const Matrix4x4 cameraMatrix = MakeAffineMatrix(cameraTransform_.scale, cameraTransform_.rotate, cameraTransform_.translate);
    const Matrix4x4 viewMatrix = Inverse(cameraMatrix);
    const Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(
        0.45f, static_cast<float>(WinApp::kClientWidth) / WinApp::kClientHeight, 0.1f, 100.0f);
    transformationData_->WVP = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));
    transformationData_->World = worldMatrix;
}

// VBV、各CBV、テクスチャSRVを設定してモデル1個分を描画する。
void Object3d::Draw() {
    auto* commandList = object3dCommon_->GetDxCommon()->GetCommandList();
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(1, transformationResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2,
        TextureManager::GetInstance()->GetSrvHandleGPU(modelData_.material.textureIndex));
    commandList->SetGraphicsRootConstantBufferView(3, directionalLightResource_->GetGPUVirtualAddress());
    commandList->DrawInstanced(static_cast<UINT>(modelData_.vertices.size()), 1, 0, 0);
}

// OBJ読み込み。既存処理とコメントをObject3dへ移植する。
Object3d::ModelData Object3d::LoadObjFile(
		const std::string& directoryPath,
		const std::string& filename) {

		ModelData modelData;
		std::vector<Vector4> positions;
		std::vector<Vector3> normals;
		std::vector<Vector2> texcoords;
		std::string line;

		std::ifstream file(directoryPath + "/" + filename);
		assert(file.is_open());

		while (std::getline(file, line)) {
			std::string identifier;
			std::istringstream s(line);
			s >> identifier;

			if (identifier == "v") {
				Vector4 position;
				s >> position.x >> position.y >> position.z;
				position.x *= -1.0f;
				position.w = 1.0f;
				positions.push_back(position);

			} else if (identifier == "vt") {
				Vector2 texcoord;
				s >> texcoord.x >> texcoord.y;
				texcoord.y = 1.0f - texcoord.y;
				texcoords.push_back(texcoord);

			} else if (identifier == "vn") {
				Vector3 normal;
				s >> normal.x >> normal.y >> normal.z;
				normal.x *= -1.0f;
				normals.push_back(normal);

			} else if (identifier == "f") {
				VertexData triangle[3];
				for (uint32_t faceVertex = 0;
					faceVertex < 3;
					++faceVertex) {

					std::string vertexDefinition;
					s >> vertexDefinition;

					std::istringstream v(vertexDefinition);
					uint32_t elementIndices[3];

					for (uint32_t element = 0;
						element < 3;
						++element) {

						std::string index;
						std::getline(v, index, '/');
						elementIndices[element] = std::stoi(index);
					}

					const Vector4 position =
						positions[elementIndices[0] - 1];
					const Vector2 texcoord =
						texcoords[elementIndices[1] - 1];
					const Vector3 normal =
						normals[elementIndices[2] - 1];

					triangle[faceVertex] = {
						position,
						texcoord,
						normal,
					};

				}
				modelData.vertices.push_back(triangle[2]);
				modelData.vertices.push_back(triangle[1]);
				modelData.vertices.push_back(triangle[0]);
			} else if (identifier == "mtllib") {
				// materialTemplateLibraryファイルの名前を取得する
				std::string materialFilename;
				s >> materialFilename;
				// 基本的にobjファイルと同一階層にmtlは存在させるので、ディレクトリ名とファイル名を渡す
				modelData.material = LoadMaterialTemplateFile(directoryPath, materialFilename);
			}
		}

		return modelData;
	}

// MTL読み込み。画像ファイルのパスを取得する。
Object3d::MaterialData Object3d::LoadMaterialTemplateFile(
		const std::string& directoryPath,
		const std::string& filename) {
		MaterialData materialData; // 構造するMaterialData
		std::string line; // ファイルから読み込んだ1行を格納するもの
		std::ifstream file(directoryPath + "/" + filename); // ファイルを開く
		assert(file.is_open()); // とりあえず開けなかったら止める

		while (std::getline(file, line)) {
			std::string identifier;
			std::istringstream s(line);
			s >> identifier;

			// identifierに応じた処理
			if (identifier == "map_Kd") {
				std::string textureFilename;
				s >> textureFilename;
				// 連結してファイルパスにする
				materialData.textureFilePath = directoryPath + "/" + textureFilename;
			}
		}

		return materialData;
	}

#include "Model.h"
#include "ModelCommon.h"
#include "DirectXCommon.h"
#include "TextureManager.h"
#include "MathFunctions.h"
#include <cassert>
#include <cstring>
#include <fstream>
#include <sstream>
using namespace MathFunctions;

// モデルの見た目に関する初期化をObject3dから移植。
void Model::Initialize(ModelCommon* modelCommon, const std::string& directoryPath, const std::string& filename) {
    assert(modelCommon && modelCommon->GetDxCommon());
    assert(modelCommon_ == nullptr);
    modelCommon_ = modelCommon;
    // 指定されたOBJファイルを読み込む。
    modelData_ = LoadObjFile(directoryPath, filename);
    CreateVertexData();
    CreateMaterialData();
    // MTLに記載された画像を一括管理へ登録する。
    auto* textureManager = TextureManager::GetInstance();
    textureManager->LoadTexture(modelData_.material.textureFilePath);
    // 描画中に文字列で検索しないよう、番号を記録しておく。
    modelData_.material.textureIndex = textureManager->GetTextureIndexByFilePath(modelData_.material.textureFilePath);
    Reset();
}

// 共有するマテリアルの初期値。
void Model::Reset() {
    // マテリアルデータの初期値を書き込む。
    materialData_->color = {1.0f, 1.0f, 1.0f, 1.0f};
    materialData_->enableLighting = false;
    materialData_->uvTransform = MakeIdentity4x4();
}

// 行列と光源はObject3d側で設定済み。モデル側は見た目だけ設定する。
void Model::Draw() {
    auto* commandList = modelCommon_->GetDxCommon()->GetCommandList();
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2,
        TextureManager::GetInstance()->GetSrvHandleGPU(modelData_.material.textureIndex));
    commandList->DrawInstanced(static_cast<UINT>(modelData_.vertices.size()), 1, 0, 0);
}

// 頂点データ作成。3Dモデルはインデックスを使わず頂点を並べて描画する。
void Model::CreateVertexData() {
    assert(!modelData_.vertices.empty());
    const size_t sizeInBytes = sizeof(VertexData) * modelData_.vertices.size();
    vertexResource_ = modelCommon_->GetDxCommon()->CreateBufferResource(sizeInBytes);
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
void Model::CreateMaterialData() {
    materialResource_ = modelCommon_->GetDxCommon()->CreateBufferResource(sizeof(Material));
    const HRESULT hr = materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
    assert(SUCCEEDED(hr));
}

// OBJ読み込み。既存処理とコメントをModelへ移植する。
Model::ModelData Model::LoadObjFile(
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
Model::MaterialData Model::LoadMaterialTemplateFile(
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


#include "Object3d.h"
#include "Object3dCommon.h"
#include "DirectXCommon.h"
#include "Model.h"
#include "ModelManager.h"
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

    // 見た目の読み込み・頂点・マテリアルはModelの初期化へ移植。
    CreateTransformationMatrixData();
    CreateDirectionalLightData();

    Reset();
}

// 頂点データ作成はModel.cppへ移植済み。


// マテリアルデータ作成はModel.cppへ移植済み。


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
    // 共有マテリアルの初期化はModel::Reset()が担当する。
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
    // 配置と光源はObject3d固有のデータを設定する。
    commandList->SetGraphicsRootConstantBufferView(1, transformationResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(3, directionalLightResource_->GetGPUVirtualAddress());
    // 3Dモデルが割り当てられていれば描画する。
    if (model_) {
        model_->Draw();
    }
}

// OBJ読み込みはModel.cppへ移植済み。


// MTL読み込みもModel.cppへ移植済み。

// 資料のオーバーロード。未登録の名前ならモデル未設定になる。
void Object3d::SetModel(const std::string& filePath) {
    model_ = ModelManager::GetInstance()->FindModel(filePath);
}

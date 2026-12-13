#pragma once

#include "MathTypes.h"
#include <cstdint>
#include <string>
#include <vector>
#include <d3d12.h>
#include <wrl.h>

class Object3dCommon;
class Model;

// 3Dオブジェクト1個分。06_04では配置・行列・光源を担当する。
class Object3d {
public: // データ型（資料どおり、Object3d内にまとめる）
    // 頂点・マテリアル・モデル構造体はModel.hへ移植。
    // 頂点シェーダーに渡す座標変換行列
    struct TransformationMatrix {
        Matrix4x4 WVP;
        Matrix4x4 World;
    };
    // 3Dオブジェクトが保持する平行光源
    struct DirectionalLight {
        Vector4 color;
        Vector3 direction;
        float intensity;
    };

public: // メンバ関数
    // 共通部を借りて行列と光源のバッファを初期化する。
    void Initialize(Object3dCommon* object3dCommon);
    // オブジェクトとカメラの姿勢から行列を更新する。
    void Update();
    // 共通描画設定の後に呼び出す。
    void Draw();
    // 姿勢と光源を初期状態に戻す。マテリアルはModel側で初期化する。
    void Reset();

    // 既存のImGuiから個別データを操作するためのアクセサ。
    Transform& GetTransform() { return transform_; }
    Transform& GetCameraTransform() { return cameraTransform_; }
    DirectionalLight& GetDirectionalLight() { return *directionalLightData_; }
    // 見た目を借りる。モデルが未設定なら描画しない。
    void SetModel(Model* model) { model_ = model; }
    // 読み込み済みモデルをファイル名で検索して割り当てる。
    void SetModel(const std::string& filePath);
    void SetScale(const Vector3& scale) { transform_.scale = scale; }
    void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }
    void SetTranslate(const Vector3& translate) { transform_.translate = translate; }
    const Vector3& GetScale() const { return transform_.scale; }
    const Vector3& GetRotate() const { return transform_.rotate; }
    const Vector3& GetTranslate() const { return transform_.translate; }

private: // バッファ生成
    void CreateTransformationMatrixData();
    void CreateDirectionalLightData();

private: // メンバ変数
    // 共通部を借りる。Object3d側ではdeleteしない。
    Object3dCommon* object3dCommon_ = nullptr;
    // 見た目への借用ポインタ。Object3d側ではdeleteしない。
    Model* model_ = nullptr;
    Transform transform_{};
    Transform cameraTransform_{};
    Microsoft::WRL::ComPtr<ID3D12Resource> transformationResource_;
    TransformationMatrix* transformationData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
    DirectionalLight* directionalLightData_ = nullptr;
};

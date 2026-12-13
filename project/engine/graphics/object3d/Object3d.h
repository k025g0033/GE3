#pragma once

#include "MathTypes.h"
#include <cstdint>
#include <string>
#include <vector>
#include <d3d12.h>
#include <wrl.h>

class Object3dCommon;

// 3Dオブジェクト1個分。06_03ではモデルの読み込みから描画までを担当する。
class Object3d {
public: // データ型（資料どおり、Object3d内にまとめる）
    // 頂点データ
    struct VertexData {
        Vector4 position;
        Vector2 texcoord;
        Vector3 normal;
    };
    // MTLファイルから読み込む画像の情報
    struct MaterialData {
        std::string textureFilePath;
        uint32_t textureIndex = 0;
    };
    // OBJファイル1個分の読み込み結果
    struct ModelData {
        std::vector<VertexData> vertices;
        MaterialData material;
    };
    // ピクセルシェーダーに渡すマテリアル
    struct Material {
        Vector4 color;
        int32_t enableLighting;
        float padding[3];
        Matrix4x4 uvTransform;
    };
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
    // 共通部を借りてモデルと各バッファを初期化する。
    void Initialize(Object3dCommon* object3dCommon);
    // オブジェクトとカメラの姿勢から行列を更新する。
    void Update();
    // 共通描画設定の後に呼び出す。
    void Draw();
    // 姿勢、マテリアル、光源を初期状態に戻す。
    void Reset();

    // 既存のImGuiから個別データを操作するためのアクセサ。
    Transform& GetTransform() { return transform_; }
    Transform& GetCameraTransform() { return cameraTransform_; }
    Material& GetMaterial() { return *materialData_; }
    DirectionalLight& GetDirectionalLight() { return *directionalLightData_; }
    const std::string& GetTextureFilePath() const { return modelData_.material.textureFilePath; }

private: // 読み込み関数とバッファ生成
    // 読み込み結果を返す関数なのでstaticとする。
    static ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);
    static MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);
    void CreateVertexData();
    void CreateMaterialData();
    void CreateTransformationMatrixData();
    void CreateDirectionalLightData();

private: // メンバ変数
    // 共通部を借りる。Object3d側ではdeleteしない。
    Object3dCommon* object3dCommon_ = nullptr;
    // 読み込んだモデルをオブジェクトごとに保持する。
    ModelData modelData_;
    Transform transform_{};
    Transform cameraTransform_{};
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    VertexData* vertexData_ = nullptr;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    Material* materialData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> transformationResource_;
    TransformationMatrix* transformationData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
    DirectionalLight* directionalLightData_ = nullptr;
};

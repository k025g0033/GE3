#pragma once

#include "MathTypes.h"
#include <d3d12.h>
#include <wrl.h>

// 前方宣言
class SpriteCommon;
class DirectXCommon;

// スプライト1枚分
class Sprite {
public: // データ型
    // 頂点データ
    struct VertexData {
        Vector4 position;
        Vector2 texcoord;
        Vector3 normal;
    };

    // マテリアルデータ
    struct Material {
        Vector4 color;
        int32_t enableLighting;
        float padding[3];
        Matrix4x4 uvTransform;
    };

    // 座標変換行列
    struct TransformationMatrix {
        Matrix4x4 WVP;
        Matrix4x4 World;
    };

public: // メンバ関数
    // 初期化
    void Initialize(SpriteCommon* spriteCommon);

    // 更新
    void Update(float screenWidth, float screenHeight);

    // 描画
    void Draw(
        ID3D12GraphicsCommandList* commandList,
        D3D12_GPU_DESCRIPTOR_HANDLE textureHandle);

    // 初期状態に戻す
    void Reset();

    // 姿勢を取得
    Transform& GetTransform() { return transform_; }

    // UV変換を取得
    Transform& GetUVTransform() { return uvTransform_; }

    // マテリアルを取得
    Material& GetMaterial() { return *materialData_; }

private: // メンバ変数
    // 借用ポインタ。ここではdeleteしない
    SpriteCommon* spriteCommon_ = nullptr;
    DirectXCommon* dxCommon_ = nullptr;

    // 姿勢とUV変換
    Transform transform_{};
    Transform uvTransform_{};

    // 頂点バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

    // インデックスバッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

    // マテリアルの定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    Material* materialData_ = nullptr;

    // 座標変換行列の定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> transformationResource_;
    TransformationMatrix* transformationData_ = nullptr;
};
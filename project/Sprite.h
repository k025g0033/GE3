#pragma once

#include "MathTypes.h"
#include <d3d12.h>
#include <wrl.h>
#include <string>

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
    void Initialize(
        SpriteCommon* spriteCommon,
        const std::string& textureFilePath);

    // 更新
    void Update(float screenWidth, float screenHeight);

    // 描画
    void Draw(ID3D12GraphicsCommandList* commandList);

    // 初期状態に戻す
    void Reset();

    // 姿勢を取得
    Transform& GetTransform() { return transform_; }

    // UV変換を取得
    Transform& GetUVTransform() { return uvTransform_; }

    // マテリアルを取得
    Material& GetMaterial() { return *materialData_; }

    // 座標の取得と設定
    const Vector2& GetPosition() const { return position_; }
    void SetPosition(const Vector2& position) { position_ = position; }

    // 回転角の取得と設定（ラジアン）
    float GetRotation() const { return rotation_; }
    void SetRotation(float rotation) { rotation_ = rotation; }

    // 色の取得と設定
    const Vector4& GetColor() const { return materialData_->color; }
    void SetColor(const Vector4& color) { materialData_->color = color; }

    // 表示サイズの取得と設定
    const Vector2& GetSize() const { return size_; }
    void SetSize(const Vector2& size) { size_ = size; }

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

    // スプライトの座標
    Vector2 position_ = { 0.0f, 0.0f };

    // スプライトの回転角（ラジアン）
    float rotation_ = 0.0f;

    // スプライトの表示サイズ
    Vector2 size_ = { 640.0f, 360.0f };

    // 使用するテクスチャ番号
    uint32_t textureIndex_ = 0;
};
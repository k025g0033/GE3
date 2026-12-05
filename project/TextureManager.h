#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <d3d12.h>
#include <wrl.h>
#include "externals/DirectXTex/DirectXTex.h"

class DirectXCommon;

// テクスチャを一括管理
class TextureManager {
public:
    using TextureHandle = uint32_t;

    // シングルトンインスタンスの取得
    static TextureManager* GetInstance();

    // 終了
    static void Finalize();

    // 初期化
    void Initialize(DirectXCommon* dxCommon);

    // テクスチャの読み込み
    void LoadTexture(const std::string& filePath);

    // ファイルパスからテクスチャ番号を取得
    uint32_t GetTextureIndexByFilePath(
        const std::string& filePath) const;

    // テクスチャ番号からGPUハンドルを取得
    D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(
        uint32_t textureIndex) const;

    // 転送完了後に中間リソースを解放
    void ReleaseUploadResources();

    // 描画に使用するヒープを設定
    void SetDescriptorHeap(
        ID3D12GraphicsCommandList* commandList);

    // テクスチャの情報を取得
    const DirectX::TexMetadata& GetMetaData(uint32_t textureIndex) const;

private:
    TextureManager() = default;
    ~TextureManager() = default;

    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

    // テクスチャ1枚分
    struct TextureData {
        std::string filePath;
        DirectX::TexMetadata metadata{};

        Microsoft::WRL::ComPtr<ID3D12Resource> resource;

        // GPU転送完了まで保持する中間リソース
        Microsoft::WRL::ComPtr<ID3D12Resource> uploadResource;

        D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU{};
        D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU{};
    };

    static TextureManager* instance_;

    // 0番はImGui用なので、1番から使用
    static constexpr uint32_t kSRVIndexTop = 1;

    // 借用ポインタ。ここではdeleteしない
    DirectXCommon* dxCommon_ = nullptr;

    // 読み込み済みテクスチャ
    std::vector<TextureData> textureDatas_;
};
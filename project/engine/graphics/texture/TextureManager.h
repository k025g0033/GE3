#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <d3d12.h>
#include <wrl.h>
#include <unordered_map>
#include "externals/DirectXTex/DirectXTex.h"
#include "SrvManager.h"

class DirectXCommon;
class SrvManager;

// テクスチャを一括管理
class TextureManager {
public:
    using TextureHandle = uint32_t;

    // シングルトンインスタンスの取得
    static TextureManager* GetInstance();

    // 終了
    static void Finalize();

    // 初期化
    void Initialize(DirectXCommon* dxCommon,SrvManager* srvManager);

    // テクスチャの読み込み
    void LoadTexture(const std::string& filePath);

    // ファイルパスからSRVインデックスを取得
    uint32_t GetSrvIndex(const std::string& filePath) const;

    // ファイルパスからGPUハンドルを取得
    D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(
        const std::string& filePath) const;

    // ファイルパスからメタデータを取得
    const DirectX::TexMetadata& GetMetaData(
        const std::string& filePath) const;

    // 転送完了後に中間リソースを解放
    void ReleaseUploadResources();

    // 描画に使用するヒープを設定
    void SetDescriptorHeap(
        ID3D12GraphicsCommandList* commandList);

    // テクスチャの情報を取得
    // 宣言は上のファイルパス指定版に統合。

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

        uint32_t srvIndex;
        D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU{};
        D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU{};
    };

    static TextureManager* instance_;

    // 0番はImGui用なので、1番から使用
    static constexpr uint32_t kSRVIndexTop = 1;

    // 借用ポインタ。ここではdeleteしない
    DirectXCommon* dxCommon_ = nullptr;
    SrvManager* srvManager = nullptr;

    // テクスチャデータ
    std::unordered_map<std::string, TextureData> textureDatas;
};
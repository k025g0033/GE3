#include "TextureManager.h"
#include "DirectXCommon.h"
#include "StringUtility.h"
#include "TextureManager.h"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <utility>

TextureManager* TextureManager::instance_ = nullptr;

// シングルトンインスタンスの取得
TextureManager* TextureManager::GetInstance() {
    if (instance_ == nullptr) {
        instance_ = new TextureManager();
    }
    return instance_;
}

// 終了
void TextureManager::Finalize() {
    delete instance_;
    instance_ = nullptr;
}

// 初期化
void TextureManager::Initialize(DirectXCommon* dxCommon,SrvManager* srvManager) {
    assert(dxCommon);
    assert(srvManager);
    assert(dxCommon_ == nullptr);

    dxCommon_ = dxCommon;
    this->srvManager = srvManager;

    // 最大枚数分の領域をあらかじめ確保
    // textureDatas_.reserve(
    //    DirectXCommon::kMaxSRVCount - kSRVIndexTop);
}

// テクスチャの読み込み
void TextureManager::LoadTexture(const std::string& filePath) {
    assert(dxCommon_);

    // 読み込み済みなら重複して読み込まない
    if (textureDatas.contains(filePath)) {
        return;
    }

    // SRVを追加で確保できるか確認
    assert(srvManager->CanAllocate());

    // 画像ファイルの読み込み
    DirectX::ScratchImage image;
    HRESULT hr = DirectX::LoadFromWICFile(
        StringUtility::ConvertString(filePath).c_str(),
        DirectX::WIC_FLAGS_FORCE_SRGB,
        nullptr,
        image);
    assert(SUCCEEDED(hr));

    // ミップマップの生成
    DirectX::ScratchImage mipImages;
    hr = DirectX::GenerateMipMaps(
        image.GetImages(),
        image.GetImageCount(),
        image.GetMetadata(),
        DirectX::TEX_FILTER_SRGB,
        0,
        mipImages);
    assert(SUCCEEDED(hr));

    // テクスチャデータを作成
    TextureData& textureData = textureDatas[filePath];
    textureData.filePath = filePath;
    textureData.metadata = mipImages.GetMetadata();
    textureData.resource =
        dxCommon_->CreateTextureResource(textureData.metadata);

    // 以前のSRV番号計算。現在はAllocate()で確保する
    // const uint32_t srvIndex =
    //     static_cast<uint32_t>(textureDatas_.size()) +
    //     kSRVIndexTop;

    // SRVの番号を確保
    textureData.srvIndex = srvManager->Allocate();

    // 確保した番号に対応するハンドルを取得
    textureData.srvHandleCPU =
        srvManager->GetCPUDescriptorHandle(textureData.srvIndex);
    textureData.srvHandleGPU =
        srvManager->GetGPUDescriptorHandle(textureData.srvIndex);

    // SRVの生成
    srvManager->CreateSRVforTexture2D(
        textureData.srvIndex,
        textureData.resource.Get(),
        textureData.metadata.format,
        static_cast<UINT>(textureData.metadata.mipLevels));

    // テクスチャデータ転送
    // 中間リソースはGPU転送完了まで保持する
    textureData.uploadResource =
        dxCommon_->UploadTextureData(
            textureData.resource,
            mipImages);

    // textureDatas[filePath]で登録済みなので不要
 // textureDatas_.push_back(std::move(textureData));
}

// ファイルパスからSRVインデックスを取得
uint32_t TextureManager::GetSrvIndex(const std::string& filePath) const {
    // 読み込み済みテクスチャを検索
    assert(textureDatas.contains(filePath));
    return textureDatas.at(filePath).srvIndex;
}

// ファイルパスからGPUハンドルを取得
D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSrvHandleGPU(
    const std::string& filePath) const {
    assert(textureDatas.contains(filePath));
    return textureDatas.at(filePath).srvHandleGPU;
}

// GPU転送完了後に中間リソースを解放
void TextureManager::ReleaseUploadResources() {
    // マップ内の全テクスチャの中間リソースを解放
    for (auto& [filePath, textureData] : textureDatas) {
        textureData.uploadResource.Reset();
    }
}

// 描画に使用するヒープを設定
void TextureManager::SetDescriptorHeap(
    ID3D12GraphicsCommandList* commandList) {

    assert(dxCommon_);

    // ヒープ設定をSRVマネージャへ委譲
    srvManager->PreDraw();
}

// テクスチャの情報を取得
const DirectX::TexMetadata& TextureManager::GetMetaData(
    const std::string& filePath) const {
    assert(textureDatas.contains(filePath));
    return textureDatas.at(filePath).metadata;
}

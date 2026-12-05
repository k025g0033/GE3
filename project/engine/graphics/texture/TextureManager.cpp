#include "TextureManager.h"
#include "DirectXCommon.h"
#include "StringUtility.h"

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
void TextureManager::Initialize(DirectXCommon* dxCommon) {
    assert(dxCommon);
    assert(dxCommon_ == nullptr);

    dxCommon_ = dxCommon;

    // 最大枚数分の領域をあらかじめ確保
    textureDatas_.reserve(
        DirectXCommon::kMaxSRVCount - kSRVIndexTop);
}

// テクスチャの読み込み
void TextureManager::LoadTexture(const std::string& filePath) {
    assert(dxCommon_);

    // 読み込み済みなら重複して読み込まない
    const auto it = std::find_if(
        textureDatas_.begin(),
        textureDatas_.end(),
        [&filePath](const TextureData& textureData) {
            return textureData.filePath == filePath;
        });

    if (it != textureDatas_.end()) {
        return;
    }

    // SRVの最大数を超えないか確認
    assert(
        textureDatas_.size() + kSRVIndexTop <
        DirectXCommon::kMaxSRVCount);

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
    TextureData textureData;
    textureData.filePath = filePath;
    textureData.metadata = mipImages.GetMetadata();
    textureData.resource =
        dxCommon_->CreateTextureResource(textureData.metadata);

    // ImGuiの0番を避けてSRVの番号を決定
    const uint32_t srvIndex =
        static_cast<uint32_t>(textureDatas_.size()) +
        kSRVIndexTop;

    textureData.srvHandleCPU =
        dxCommon_->GetSRVCPUDescriptorHandle(srvIndex);
    textureData.srvHandleGPU =
        dxCommon_->GetSRVGPUDescriptorHandle(srvIndex);

    // SRVの生成
    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = textureData.metadata.format;
    srvDesc.Shader4ComponentMapping =
        D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels =
        static_cast<UINT>(textureData.metadata.mipLevels);

    dxCommon_->GetDevice()->CreateShaderResourceView(
        textureData.resource.Get(),
        &srvDesc,
        textureData.srvHandleCPU);

    // テクスチャデータ転送
    // 中間リソースはGPU転送完了まで保持する
    textureData.uploadResource =
        dxCommon_->UploadTextureData(
            textureData.resource,
            mipImages);

    // 読み込み済みデータとして登録
    textureDatas_.push_back(std::move(textureData));
}

// ファイルパスからテクスチャ番号を取得
uint32_t TextureManager::GetTextureIndexByFilePath(
    const std::string& filePath) const {

    const auto it = std::find_if(
        textureDatas_.begin(),
        textureDatas_.end(),
        [&filePath](const TextureData& textureData) {
            return textureData.filePath == filePath;
        });

    assert(it != textureDatas_.end());

    return static_cast<uint32_t>(
        std::distance(textureDatas_.begin(), it));
}

// テクスチャ番号からGPUハンドルを取得
D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSrvHandleGPU(
    uint32_t textureIndex) const {

    assert(textureIndex < textureDatas_.size());
    return textureDatas_[textureIndex].srvHandleGPU;
}

// GPU転送完了後に中間リソースを解放
void TextureManager::ReleaseUploadResources() {
    for (TextureData& textureData : textureDatas_) {
        textureData.uploadResource.Reset();
    }
}

// 描画に使用するヒープを設定
void TextureManager::SetDescriptorHeap(
    ID3D12GraphicsCommandList* commandList) {

    assert(dxCommon_);

    ID3D12DescriptorHeap* heaps[] = {
        dxCommon_->GetSrvDescriptorHeap()
    };

    commandList->SetDescriptorHeaps(1, heaps);
}

// テクスチャの情報を取得
const DirectX::TexMetadata& TextureManager::GetMetaData(
    uint32_t textureIndex) const {

    assert(textureIndex < textureDatas_.size());
    return textureDatas_[textureIndex].metadata;
}
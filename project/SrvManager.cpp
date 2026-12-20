#include "SrvManager.h"
#include <cassert>

const uint32_t SrvManager::kMaxSRVCount = 512;

void SrvManager::Initialize(DirectXCommon* dxCommon) {
	assert(dxCommon);

	// 引数で受け取ってメンバ変数に記録する
	this->directXCommon = dxCommon;

	// デスクリプタヒープの生成
	descriptorHeap = directXCommon->CreateDescriptorHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, kMaxSRVCount, true);
	// デスクリプタ1個分のサイズを取得して記録
	descriptorSize = directXCommon->GetDevice()->GetDescriptorHandleIncrementSize
	(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
}

uint32_t SrvManager::Allocate() {
	// 最大数を超えて確保しないかチェック
	assert(useIndex < kMaxSRVCount);

	// return する番号を一旦記憶しておく
	uint32_t index = useIndex;
	// 次回のために番号を１進める
	useIndex++;
	// 上で記憶した番号をreturn
	return index;

}

D3D12_CPU_DESCRIPTOR_HANDLE SrvManager::GetCPUDescriptorHandle(uint32_t index) {
	D3D12_CPU_DESCRIPTOR_HANDLE handleCPU =
		descriptorHeap->GetCPUDescriptorHandleForHeapStart();

	handleCPU.ptr +=
		static_cast<SIZE_T>(descriptorSize) * index;

	return handleCPU;
}

D3D12_GPU_DESCRIPTOR_HANDLE SrvManager::GetGPUDescriptorHandle(uint32_t index) {
	D3D12_GPU_DESCRIPTOR_HANDLE handleGPU =
		descriptorHeap->GetGPUDescriptorHandleForHeapStart();

	handleGPU.ptr +=
		static_cast<UINT64>(descriptorSize) * index;

	return handleGPU;
}

void SrvManager::CreateSRVforTexture2D(uint32_t srvIndex, ID3D12Resource* pResource, DXGI_FORMAT Format, UINT MipLevels) {
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};

	// 画像の形式
	srvDesc.Format = Format;
	// RGBAを通常の並びでシェーダーへ渡す
	srvDesc.Shader4ComponentMapping =
		D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	// 2Dテクスチャとして参照する
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	// 使用するミップマップの数。引数から受け取る
	srvDesc.Texture2D.MipLevels =MipLevels;

	directXCommon->GetDevice()->CreateShaderResourceView(pResource, &srvDesc, GetCPUDescriptorHandle(srvIndex));
}

void SrvManager::PreDraw() {
	// 描画時のDescriptorの設定
	ID3D12DescriptorHeap* descriptorHeaps[] = { descriptorHeap.Get() };
	directXCommon->GetCommandList()->SetDescriptorHeaps(1, descriptorHeaps);
}

void SrvManager::SetGraphicsRootDescriptorTable(UINT RootParameterIndex, uint32_t srvIndex) {
	directXCommon->GetCommandList()->SetGraphicsRootDescriptorTable(RootParameterIndex, GetGPUDescriptorHandle(srvIndex));
}

bool SrvManager::CanAllocate() const {
	return useIndex < kMaxSRVCount;
}
// Structured Bufferをシェーダーから参照するためのSRVを生成
void SrvManager::CreateSRVforStructureBuffer(
    uint32_t srvIndex, ID3D12Resource* pResource,
    UINT numElements, UINT structureByteStride) {
    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    // 構造体の形式はストライドで指定するため、フォーマットはUNKNOWN
    srvDesc.Format = DXGI_FORMAT_UNKNOWN;
    srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    srvDesc.Buffer.FirstElement = 0;
    srvDesc.Buffer.NumElements = numElements;
    srvDesc.Buffer.StructureByteStride = structureByteStride;
    srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
    directXCommon->GetDevice()->CreateShaderResourceView(
        pResource, &srvDesc, GetCPUDescriptorHandle(srvIndex));
}

#pragma once
#include "DirectXCommon.h"

// SRV管理
class SrvManager
{
public:
	// ImGui初期化へ貸し出すSRVヒープ
	ID3D12DescriptorHeap* GetDescriptorHeap() const { return descriptorHeap.Get(); }
	// 初期化
	void Initialize(DirectXCommon* dxCommon);

	void PreDraw();

	uint32_t Allocate();

	// SRV番号からCPU／GPUハンドルを取得
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(uint32_t index);
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(uint32_t index);

	// SRV生成(テクスチャ用)
	void CreateSRVforTexture2D(uint32_t srvIndex, ID3D12Resource* pResource, DXGI_FORMAT Format, UINT MipLevels);
	// SRV生成(Structured Buffer用)
	void CreateSRVforStructureBuffer(uint32_t srvIndex, ID3D12Resource* pResource, UINT numElements, UINT structureByteStride);

	void SetGraphicsRootDescriptorTable(UINT RootParameterIndex, uint32_t srvIndex);

	// SRVを追加で確保できるか確認
	bool CanAllocate() const;

private:
	// DdirectX基盤への借用ポインタ
	DirectXCommon* directXCommon = nullptr;

	// 最大SRV数(最大値テクスチャ枚数)
	static const uint32_t kMaxSRVCount;
	// SRV用のでスクリプタサイズ
	uint32_t descriptorSize = 0;
	// SRV用のでスクリプタヒープ
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptorHeap;

	// 次の使用するSRVインデックス
	uint32_t useIndex = 0;
};


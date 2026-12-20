#include "ImGuiManager.h"
#include "WinApp.h"
#include "DirectXCommon.h"
#include "SrvManager.h"
#include <cassert>

DirectXCommon* ImGuiManager::dxCommon_ = nullptr;
SrvManager* ImGuiManager::srvManager_ = nullptr;

void ImGuiManager::Initialize(WinApp* winApp, DirectXCommon* dxCommon, SrvManager* srvManager) {
#ifdef USE_IMGUI
    assert(winApp && dxCommon && srvManager);
    dxCommon_ = dxCommon;
    srvManager_ = srvManager;
    // コンテキストを生成し、標準のダークスタイルを設定
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    const bool win32Initialized = ImGui_ImplWin32_Init(winApp->GetHwnd());
    assert(win32Initialized);
    // 現在のImGuiでは初期化情報とSRV確保用コールバックを渡す
    ImGui_ImplDX12_InitInfo initInfo{};
    initInfo.Device = dxCommon->GetDevice();
    initInfo.CommandQueue = dxCommon->GetCommandQueue();
    initInfo.NumFramesInFlight = static_cast<int>(dxCommon->GetSwapChainResourcesNum());
    initInfo.RTVFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    initInfo.SrvDescriptorHeap = srvManager->GetDescriptorHeap();
    initInfo.UserData = srvManager;
    initInfo.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo* info,
        D3D12_CPU_DESCRIPTOR_HANDLE* cpu, D3D12_GPU_DESCRIPTOR_HANDLE* gpu) {
        auto* manager = static_cast<SrvManager*>(info->UserData);
        assert(manager->CanAllocate());
        const uint32_t index = manager->Allocate();
        *cpu = manager->GetCPUDescriptorHandle(index);
        *gpu = manager->GetGPUDescriptorHandle(index);
    };
    // 資料通り、現段階のSRV管理には個別解放機能を設けていない
    initInfo.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo*,
        D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE) {};
    const bool dx12Initialized = ImGui_ImplDX12_Init(&initInfo);
    assert(dx12Initialized);
#endif
}

void ImGuiManager::Begin() {
#ifdef USE_IMGUI
    // 表示項目を受け付けるフレームを開始
    ImGui_ImplDX12_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
#endif
}

void ImGuiManager::End() {
#ifdef USE_IMGUI
    // UIを描画データへまとめる
    ImGui::Render();
#endif
}

void ImGuiManager::Draw() {
#ifdef USE_IMGUI
    // 初期化時に渡したSRVヒープを設定してGPUコマンドを記録
    srvManager_->PreDraw();
    ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), dxCommon_->GetCommandList());
#endif
}

void ImGuiManager::Finalize() {
#ifdef USE_IMGUI
    // SRVマネージャとDirectX基盤より先に終了する
    ImGui_ImplDX12_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    srvManager_ = nullptr;
    dxCommon_ = nullptr;
#endif
}

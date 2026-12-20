#pragma once
// ImGuiを使う箇所はこのヘッダーにインクルードをまとめる
#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_dx12.h"
#include "externals/imgui/imgui_impl_win32.h"
#endif
class WinApp;
class DirectXCommon;
class SrvManager;

// ImGuiの初期化・フレーム処理・描画・終了を管理
class ImGuiManager {
public:
    static void Initialize(WinApp* winApp, DirectXCommon* dxCommon, SrvManager* srvManager);
    static void Finalize();
    static void Begin();
    static void End();
    static void Draw();
private:
    static DirectXCommon* dxCommon_;
    static SrvManager* srvManager_;
};

#pragma once

#include <d3d12.h>
#include <wrl.h>

// 前方宣言
class DirectXCommon;

// スプライト共通部
class SpriteCommon {
public: // メンバ関数
    // 初期化
    void Initialize(DirectXCommon* dxCommon);

    // スプライト共通の描画設定
    void SetupDraw();

    // DirectX基盤を取得
    DirectXCommon* GetDxCommon() const {
        return dxCommon_;
    }

private: // メンバ変数
    // DirectX基盤への借用ポインタ
    // このクラスではdeleteしない
    DirectXCommon* dxCommon_ = nullptr;

    // ルートシグネチャの生成
void CreateRootSignature(ID3D12Device* device);

// グラフィックスパイプラインの生成
void CreateGraphicsPipeline(ID3D12Device* device);

// 描画ルール
Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_;

};
#pragma once

#include <d3d12.h>
#include <wrl.h>

class DirectXCommon;

// 3Dオブジェクト全体で共有する描画ルールを管理する。
// 06_01では初期化の窓口を用意し、06_02で描画設定を移植した。
class Object3dCommon {
public:
    // DirectX基盤を借りて、共有の描画ルールを生成する。
    void Initialize(DirectXCommon* dxCommon);

    // 3Dオブジェクトの描画前に一度呼び出す共通描画設定。
    void SetupDraw();

    // 個々の3DオブジェクトへDirectX基盤を貸し出す。
    DirectXCommon* GetDxCommon() const { return dxCommon_; }

private: // メンバ関数
    // シェーダーへ渡すデータの配置を定義する。
    void CreateRootSignature(ID3D12Device* device);

    // シェーダー、頂点形式、深度判定などの描画ルールを生成する。
    void CreateGraphicsPipeline(ID3D12Device* device);

private: // メンバ変数
    // 借用ポインタ。このクラスではdeleteしない。所有権はGame側にある。
    DirectXCommon* dxCommon_ = nullptr;

    // 全3Dオブジェクトで共有する。ComPtrが終了時に解放する。
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_;
};

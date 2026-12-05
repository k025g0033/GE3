#pragma once

// 前方宣言
class DirectXCommon;

// スプライト共通部
class SpriteCommon {
public: // メンバ関数
    // 初期化
    void Initialize(DirectXCommon* dxCommon);

    // DirectX基盤を取得
    DirectXCommon* GetDxCommon() const {
        return dxCommon_;
    }

private: // メンバ変数
    // DirectX基盤への借用ポインタ
    // このクラスではdeleteしない
    DirectXCommon* dxCommon_ = nullptr;
};
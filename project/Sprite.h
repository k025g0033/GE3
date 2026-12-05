#pragma once

// 前方宣言
class SpriteCommon;

// スプライト1枚分
class Sprite {
public: // メンバ関数
    // 初期化
    void Initialize(SpriteCommon* spriteCommon);

private: // メンバ変数
    // スプライト共通部への借用ポインタ
    // このクラスではdeleteしない
    SpriteCommon* spriteCommon_ = nullptr;
};
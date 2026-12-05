#include "SpriteCommon.h"
#include <cassert>

// スプライト共通部の初期化
void SpriteCommon::Initialize(DirectXCommon* dxCommon) {
    // 有効なインスタンスが渡されたか確認
    assert(dxCommon);

    // 借りてきたDirectX基盤を記録
    dxCommon_ = dxCommon;
}
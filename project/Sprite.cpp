#include "Sprite.h"
#include "SpriteCommon.h"
#include <cassert>

// スプライトの初期化
void Sprite::Initialize(SpriteCommon* spriteCommon) {
    // 有効なインスタンスが渡されたか確認
    assert(spriteCommon);

    // 借りてきたスプライト共通部を記録
    spriteCommon_ = spriteCommon;
}
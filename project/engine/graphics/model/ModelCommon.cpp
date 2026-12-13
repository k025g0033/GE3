#include "ModelCommon.h"
#include "DirectXCommon.h"
#include <cassert>

// バッファ生成に必要なDirectX基盤のポインタを記録する。
void ModelCommon::Initialize(DirectXCommon* dxCommon) {
    assert(dxCommon);
    assert(dxCommon_ == nullptr);
    dxCommon_ = dxCommon;
}

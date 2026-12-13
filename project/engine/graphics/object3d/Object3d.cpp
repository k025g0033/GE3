#include "Object3d.h"
#include "Object3dCommon.h"
#include <cassert>

// シーンに配置する3Dオブジェクトを初期化する。
void Object3d::Initialize(Object3dCommon* object3dCommon) {
    assert(object3dCommon);
    assert(object3dCommon->GetDxCommon());
    assert(object3dCommon_ == nullptr);
    object3dCommon_ = object3dCommon;
}

#pragma once

class Object3dCommon;

// 3Dオブジェクト1個分のクラス。
// 06_01では生成・初期化・解放までを接続する。
// モデルの読み込みや描画の移植は、次の段階で行う。
class Object3d {
public:
    // 共通部の初期化が完了してから呼び出す。
    void Initialize(Object3dCommon* object3dCommon);

private:
    // 共通部を借りる。Object3d側ではdeleteしない。
    Object3dCommon* object3dCommon_ = nullptr;
};

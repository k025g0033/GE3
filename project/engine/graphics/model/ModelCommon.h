#pragma once
class DirectXCommon;

// モデル共通部。DirectX基盤を借り、モデルに貸し出す。
class ModelCommon {
public:
    void Initialize(DirectXCommon* dxCommon);
    DirectXCommon* GetDxCommon() const { return dxCommon_; }
private:
    // 基盤の所有権はGame側。ここではdeleteしない。
    DirectXCommon* dxCommon_ = nullptr;
};

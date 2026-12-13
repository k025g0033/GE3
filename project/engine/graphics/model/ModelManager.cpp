#include "ModelManager.h"
#include "DirectXCommon.h"
#include <cassert>
#include <utility>

ModelManager* ModelManager::instance_ = nullptr;
std::map<std::string, std::unique_ptr<Model>> ModelManager::models_;

// 初回だけ生成し、以後は同じインスタンスを返す。
ModelManager* ModelManager::GetInstance() {
    if (instance_ == nullptr) {
        instance_ = new ModelManager();
    }
    return instance_;
}

// 借用しているObject3dを先に解放してから呼び出す。
void ModelManager::Finalize() {
    if (instance_ == nullptr) { return; }
    // 各モデルを解放してから、その依存先の共通部を解放する。
    models_.clear();
    delete instance_->modelCommon_;
    instance_->modelCommon_ = nullptr;
    delete instance_;
    instance_ = nullptr;
}

// DirectX基盤の初期化後に呼び出す。
void ModelManager::Initialize(DirectXCommon* dxCommon) {
    assert(dxCommon);
    assert(modelCommon_ == nullptr);
    modelCommon_ = new ModelCommon();
    modelCommon_->Initialize(dxCommon);
}

void ModelManager::LoadModel(const std::string& filePath) {
    assert(modelCommon_);
    // 読み込み済みなら早期returnして、重複生成を防ぐ。
    if (models_.contains(filePath)) { return; }
    auto model = std::make_unique<Model>();
    model->Initialize(modelCommon_, "Resources", filePath);
    // コピーできないunique_ptrの所有権をコンテナへ移す。
    models_.insert(std::make_pair(filePath, std::move(model)));
}

Model* ModelManager::FindModel(const std::string& filePath) {
    // 格納されているモデルを借用ポインタとして返す。
    if (models_.contains(filePath)) {
        return models_.at(filePath).get();
    }
    return nullptr;
}

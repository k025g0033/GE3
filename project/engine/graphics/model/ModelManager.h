#pragma once
#include "Model.h"
#include "ModelCommon.h"
#include <map>
#include <memory>
#include <string>
class DirectXCommon;

// 読み込み済みモデルと共通部を一括管理するシングルトン。
class ModelManager {
public:
    static ModelManager* GetInstance();
    static void Finalize();
    void Initialize(DirectXCommon* dxCommon);
    // Resources配下のOBJファイル名をキーとして登録する。
    void LoadModel(const std::string& filePath);
    // 未登録ならnullptr。返すポインタは借用なのでdeleteしない。
    Model* FindModel(const std::string& filePath);
private:
    ModelManager() = default;
    ~ModelManager() = default;
    ModelManager(const ModelManager&) = delete;
    ModelManager& operator=(const ModelManager&) = delete;
    static ModelManager* instance_;
    // unique_ptrが個々のモデルを所有する。
    static std::map<std::string, std::unique_ptr<Model>> models_;
    // モデル共通部の生成・解放もこのクラスが担当する。
    ModelCommon* modelCommon_ = nullptr;
};

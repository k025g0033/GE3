#pragma once
#include "MathTypes.h"
#include <cstdint>
#include <string>
#include <vector>
#include <d3d12.h>
#include <wrl.h>

class ModelCommon;

// 見た目を担当する3Dモデル。同じModelを複数のObject3dから借りられる。
class Model {
public: // Object3dから移植したデータ型
    // 頂点データ
    struct VertexData {
        Vector4 position;
        Vector2 texcoord;
        Vector3 normal;
    };
    // MTLファイルから読み込む画像の情報
    struct MaterialData {
        std::string textureFilePath;
        uint32_t textureIndex = 0;
    };
    // OBJファイル1個分の読み込み結果
    struct ModelData {
        std::vector<VertexData> vertices;
        MaterialData material;
    };
    // ピクセルシェーダーに渡すマテリアル
    struct Material {
        Vector4 color;
        int32_t enableLighting;
        float padding[3];
        Matrix4x4 uvTransform;
    };
public:
    // 06_05: ディレクトリとファイル名を受け取ってモデルを読み込む。
    void Initialize(ModelCommon* modelCommon, const std::string& directoryPath, const std::string& filename);
    // 頂点・マテリアル・テクスチャを設定して描画する。
    void Draw();
    void Reset();
    Material& GetMaterial() { return *materialData_; }
    const std::string& GetTextureFilePath() const { return modelData_.material.textureFilePath; }

private:
    // 読み込み結果を返す関数なのでstaticとする。
    static ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);
    static MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);
    void CreateVertexData();
    void CreateMaterialData();

    // 借用ポインタ。Model側ではdeleteしない。
    ModelCommon* modelCommon_ = nullptr;
    // 読み込んだモデルを保持する。
    ModelData modelData_;
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    VertexData* vertexData_ = nullptr;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    Material* materialData_ = nullptr;
};

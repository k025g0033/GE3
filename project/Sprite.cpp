#include "Sprite.h"
#include "SpriteCommon.h"
#include "DirectXCommon.h"
#include "MathFunctions.h"
#include <cassert>

using namespace MathFunctions;

// スプライトの初期化
void Sprite::Initialize(SpriteCommon* spriteCommon) {
    assert(spriteCommon);

    // 借りてきた共通部を記録
    spriteCommon_ = spriteCommon;

    // 共通部からDirectX基盤を借りる
    dxCommon_ = spriteCommon_->GetDxCommon();

	vertexResource_ = dxCommon_->CreateBufferResource(sizeof(VertexData) * 6);
	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * 6;
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	VertexData* vertices = nullptr;
	HRESULT hr = vertexResource_->Map(
		0, nullptr, reinterpret_cast<void**>(&vertices));
	assert(SUCCEEDED(hr));
	vertices[0] = { {0.0f, 360.0f, 0.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, -1.0f} };
	vertices[1] = { {0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, -1.0f} };
	vertices[2] = { {640.0f, 360.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 0.0f, -1.0f} };
	vertices[3] = { {0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, -1.0f} };
	vertices[4] = { {640.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f, -1.0f} };
	vertices[5] = { {640.0f, 360.0f, 0.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 0.0f, -1.0f} };

	indexResource_ = dxCommon_->CreateBufferResource(sizeof(uint32_t) * 6);

	indexBufferView_.BufferLocation =
		indexResource_->GetGPUVirtualAddress();
	indexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;
	indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

	uint32_t* indices = nullptr;
	hr = indexResource_->Map(
		0, nullptr, reinterpret_cast<void**>(&indices));
	assert(SUCCEEDED(hr));

	indices[0] = 0;
	indices[1] = 1;
	indices[2] = 2;
	indices[3] = 3;
	indices[4] = 4;
	indices[5] = 5;

	materialResource_ = dxCommon_->CreateBufferResource(sizeof(Material));
	hr = materialResource_->Map(
		0, nullptr, reinterpret_cast<void**>(&materialData_));
	assert(SUCCEEDED(hr));

	transformationResource_ =
		dxCommon_->CreateBufferResource(sizeof(TransformationMatrix));
	hr = transformationResource_->Map(
		0, nullptr, reinterpret_cast<void**>(&transformationData_));
	assert(SUCCEEDED(hr));

	Reset();
}

// 更新
void Sprite::Update(float screenWidth, float screenHeight) {
	const Matrix4x4 worldMatrix = MakeAffineMatrix(
		transform_.scale, transform_.rotate, transform_.translate);
	const Matrix4x4 projectionMatrix = MakeOrthographicMatrix(
		0.0f, 0.0f, screenWidth, screenHeight, 0.0f, 100.0f);
	transformationData_->WVP = Multiply(worldMatrix, projectionMatrix);
	transformationData_->World = worldMatrix;
	Matrix4x4 uvTransformMatrix =
		MakeScaleMatrix(uvTransform_.scale);
	uvTransformMatrix = Multiply(
		uvTransformMatrix,
		MakeRotateZMatrix(uvTransform_.rotate.z));
	uvTransformMatrix = Multiply(
		uvTransformMatrix,
		MakeTranslateMatrix(uvTransform_.translate));
	materialData_->uvTransform = uvTransformMatrix;
}

// 描画
void Sprite::Draw(
	ID3D12GraphicsCommandList* commandList,
	D3D12_GPU_DESCRIPTOR_HANDLE textureHandle) {
	commandList->SetGraphicsRootConstantBufferView(
		0, materialResource_->GetGPUVirtualAddress());
	commandList->IASetVertexBuffers(
		0, 1, &vertexBufferView_);
	commandList->IASetIndexBuffer(
		&indexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(
		1, transformationResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootDescriptorTable(
		2, textureHandle);
	commandList->DrawIndexedInstanced(
		6, 1, 0, 0, 0);
}

// 初期状態に戻す
void Sprite::Reset() {
	transform_ = {
			{1.0f, 1.0f, 1.0f},
			{0.0f, 0.0f, 0.0f},
			{0.0f, 0.0f, 0.0f},
	};
	uvTransform_ = {
	 {1.0f, 1.0f, 1.0f},
	 {0.0f, 0.0f, 0.0f},
	 {0.0f, 0.0f, 0.0f},
	};
	materialData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	materialData_->enableLighting = false;
	materialData_->uvTransform = MakeIdentity4x4();
	transformationData_->WVP = MakeIdentity4x4();
	transformationData_->World = MakeIdentity4x4();
}
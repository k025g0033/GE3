#include "Sprite.h"
#include "SpriteCommon.h"
#include "DirectXCommon.h"
#include "MathFunctions.h"
#include <cassert>
#include "TextureManager.h"

using namespace MathFunctions;

// スプライトの初期化
void Sprite::Initialize(
	SpriteCommon* spriteCommon,
	const std::string& textureFilePath) {
	assert(spriteCommon);

    // 借りてきた共通部を記録
    spriteCommon_ = spriteCommon;

    // 共通部からDirectX基盤を借りる
    dxCommon_ = spriteCommon_->GetDxCommon();

	vertexResource_ = dxCommon_->CreateBufferResource(sizeof(VertexData) * 6);
	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * 6;
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	// 頂点データを更新時にも書き換えられるように保持
	HRESULT hr = vertexResource_->Map(
		0, nullptr, reinterpret_cast<void**>(&vertexData_));
	assert(SUCCEEDED(hr));
	// 左下
	vertexData_[0] = {
		{0.0f, 1.0f, 0.0f, 1.0f},
		{0.0f, 1.0f},
		{0.0f, 0.0f, -1.0f}
	};

	// 左上
	vertexData_[1] = {
		{0.0f, 0.0f, 0.0f, 1.0f},
		{0.0f, 0.0f},
		{0.0f, 0.0f, -1.0f}
	};

	// 右下
	vertexData_[2] = {
		{1.0f, 1.0f, 0.0f, 1.0f},
		{1.0f, 1.0f},
		{0.0f, 0.0f, -1.0f}
	};

	// 左上
	vertexData_[3] = {
		{0.0f, 0.0f, 0.0f, 1.0f},
		{0.0f, 0.0f},
		{0.0f, 0.0f, -1.0f}
	};

	// 右上
	vertexData_[4] = {
		{1.0f, 0.0f, 0.0f, 1.0f},
		{1.0f, 0.0f},
		{0.0f, 0.0f, -1.0f}
	};

	// 右下
	vertexData_[5] = {
		{1.0f, 1.0f, 0.0f, 1.0f},
		{1.0f, 1.0f},
		{0.0f, 0.0f, -1.0f}
	};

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

	// 使用するテクスチャ番号を記録
	textureFilePath_ = textureFilePath;
	textureIndex_ = textureFilePath.empty() ? UINT32_MAX :
		TextureManager::GetInstance()->GetSrvIndex(textureFilePath);

	// テクスチャ番号が決まってから初期状態を設定
	Reset();
}

// 更新
void Sprite::Update(float screenWidth, float screenHeight) {
	
	// アンカーポイントを基準に頂点座標を計算
	float left = 0.0f - anchorPoint_.x;
	float right = 1.0f - anchorPoint_.x;
	float top = 0.0f - anchorPoint_.y;
	float bottom = 1.0f - anchorPoint_.y;

	// 左右反転
	if (isFlipX_) {
		left = -left;
		right = -right;
	}

	// 上下反転
	if (isFlipY_) {
		top = -top;
		bottom = -bottom;
	}

	// 頂点座標を更新
	// 左下
	vertexData_[0].position = { left, bottom, 0.0f, 1.0f };
	// 左上
	vertexData_[1].position = { left, top, 0.0f, 1.0f };
	// 右下
	vertexData_[2].position = { right, bottom, 0.0f, 1.0f };
	// 左上
	vertexData_[3].position = { left, top, 0.0f, 1.0f };
	// 右上
	vertexData_[4].position = { right, top, 0.0f, 1.0f };
	// 右下
	vertexData_[5].position = { right, bottom, 0.0f, 1.0f };

	// テクスチャ設定済みの場合だけ切り取り範囲を反映
	if (textureIndex_ != UINT32_MAX) {
		// 画像の幅・高さを取得
		const auto& metadata =
			TextureManager::GetInstance()->GetMetaData(textureFilePath_);

		const float textureWidth =
			static_cast<float>(metadata.width);
		const float textureHeight =
			static_cast<float>(metadata.height);

		// ピクセル単位の切り取り範囲を0～1のUV座標に変換
		const float texLeft = textureLeftTop_.x / textureWidth;
		const float texRight =
			(textureLeftTop_.x + textureSize_.x) / textureWidth;
		const float texTop = textureLeftTop_.y / textureHeight;
		const float texBottom =
			(textureLeftTop_.y + textureSize_.y) / textureHeight;

		// テクスチャ座標を更新
		vertexData_[0].texcoord = { texLeft, texBottom };
		vertexData_[1].texcoord = { texLeft, texTop };
		vertexData_[2].texcoord = { texRight, texBottom };
		vertexData_[3].texcoord = { texLeft, texTop };
		vertexData_[4].texcoord = { texRight, texTop };
		vertexData_[5].texcoord = { texRight, texBottom };
	}
	
	// スプライトの設定値を姿勢に反映
	transform_.translate = { position_.x, position_.y, 0.0f };
	transform_.rotate = { 0.0f, 0.0f, rotation_ };
	transform_.scale = { size_.x, size_.y, 1.0f };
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
void Sprite::Draw(ID3D12GraphicsCommandList* commandList) {
	// テクスチャ未設定のスプライトは描画しない
	if (textureIndex_ == UINT32_MAX) {
		return;
	}
	commandList->SetGraphicsRootConstantBufferView(
		0, materialResource_->GetGPUVirtualAddress());
	commandList->IASetVertexBuffers(
		0, 1, &vertexBufferView_);
	commandList->IASetIndexBuffer(
		&indexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(
		1, transformationResource_->GetGPUVirtualAddress());
	// このスプライトが使用するテクスチャを設定
	commandList->SetGraphicsRootDescriptorTable(
		2,
		TextureManager::GetInstance()->GetSrvHandleGPU(
			textureFilePath_));
	commandList->DrawIndexedInstanced(
		6, 1, 0, 0, 0);
}

// 初期状態に戻す
void Sprite::Reset() {
	// 座標・回転角・表示サイズを初期状態に戻す
	position_ = { 0.0f, 0.0f };
	rotation_ = 0.0f;
	// 基準点・反転・切り取り範囲を初期状態に戻す
	anchorPoint_ = { 0.0f, 0.0f };
	isFlipX_ = false;
	isFlipY_ = false;
	textureLeftTop_ = { 0.0f, 0.0f };

	// 画像全体を、画像本来のサイズで表示
	AdjustTextureSize();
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

// 画像全体のサイズを初期値にする
void Sprite::AdjustTextureSize() {
	// テクスチャ未設定時の初期サイズ
	if (textureIndex_ == UINT32_MAX) {
		textureSize_ = { 0.0f, 0.0f };
		size_ = { 100.0f, 100.0f };
		return;
	}

	const auto& metadata =
		TextureManager::GetInstance()->GetMetaData(textureFilePath_);

	textureSize_ = {
		static_cast<float>(metadata.width),
		static_cast<float>(metadata.height)
	};

	// 表示サイズも画像本来のサイズに合わせる
	size_ = textureSize_;
}

// 読み込み済みテクスチャを設定
void Sprite::SetTextureFilePath(const std::string& textureFilePath) {
	// 有効なテクスチャ番号か確認
	if (!textureFilePath.empty()) {
		TextureManager::GetInstance()->GetMetaData(textureFilePath);
	}

	textureFilePath_ = textureFilePath;
	textureIndex_ = textureFilePath.empty() ? UINT32_MAX :
		TextureManager::GetInstance()->GetSrvIndex(textureFilePath);
	textureLeftTop_ = { 0.0f, 0.0f };
	AdjustTextureSize();
}
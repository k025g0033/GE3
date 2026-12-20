// 自作クラスを使わず、このファイル内の変数と通常の関数で処理する。
// 読む順番: 末尾のWinMain → Gameの初期化・更新・描画・終了 → 各機能。
// namespaceは同名の変数・関数を区別するための名前の整理に使用する。
#define DIRECTINPUT_VERSION 0x0800
#include <Windows.h>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <d3d12.h>
#include <dinput.h>
#include <dxcapi.h>
#include <dxgi1_6.h>
#include <dxgidebug.h>
#include <format>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <wrl.h>
#include <xaudio2.h>
#include <utility>
#include "externals/DirectXTex/DirectXTex.h"
#include "externals/DirectXTex/d3dx12.h"
#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_dx12.h"
#include "externals/imgui/imgui_impl_win32.h"
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
#endif
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "xaudio2.lib")

#include "Input.h"
#include "WinApp.h"
#include "DirectXCommon.h"
#include "D3DResourceLeakChecker.h"
#include "Logger.h"
#include "StringUtility.h"
#include "SpriteCommon.h"
#include "Sprite.h"
#include "MathTypes.h"
#include "MathFunctions.h"
#include "TextureManager.h"
#include "Object3dCommon.h"
#include "Object3d.h"
#include "Model.h"
#include "ModelManager.h"
#include "SrvManager.h"
#include "ImGuiManager.h"

// このcpp内で数学関数を短い名前で使う
using namespace MathFunctions;


// ============================================================================
// 2. ウィンドウの作成とメッセージ処理
// ============================================================================
namespace LegacyWinApp {
	// 使用するデータと関数の宣言

	void Finalize();


	void Initialize(const wchar_t* title, int32_t clientWidth, int32_t clientHeight);


	LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

	constexpr const wchar_t* kWindowClassName = L"CG2WindowClass";
	HINSTANCE instance_ = nullptr;
	HWND hwnd_ = nullptr;

	HWND GetHwnd() { return hwnd_; }

	// 処理の実装

	void Initialize(const wchar_t* title, int32_t clientWidth, int32_t clientHeight) {

	}

	LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
#ifdef USE_IMGUI
		if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
			return true;
		}
#endif

		if (msg == WM_DESTROY) {
			PostQuitMessage(0);
			return 0;
		}

		return DefWindowProc(hwnd, msg, wparam, lparam);
	}

} // namespace WinApp

// ============================================================================
// 3. DirectX 12の初期化・描画開始・GPU同期
// ============================================================================


// ============================================================================
// 4. キーボードとマウスの入力
// ============================================================================
namespace LegacyInput {
	// 使用するデータと関数の宣言

	void Initialize(HINSTANCE hInstance, HWND hwnd);
	void Update();
	bool IsKeyPressed(uint8_t keyNumber);
	bool IsKeyReleased(uint8_t keyNumber);
	bool IsKeyTriggered(uint8_t keyNumber);
	bool IsKeyReleasedTriggered(uint8_t keyNumber);


	Microsoft::WRL::ComPtr<IDirectInput8> directInput_;
	Microsoft::WRL::ComPtr<IDirectInputDevice8> keyboard_;
	Microsoft::WRL::ComPtr<IDirectInputDevice8> mouse_;
	BYTE key_[256]{};
	BYTE keyPre_[256]{};
	DIMOUSESTATE2 mouseState_{};

	const DIMOUSESTATE2& GetMouseState() { return mouseState_; }

	// 処理の実装


	void Initialize(HINSTANCE hInstance, HWND hwnd) {

		HRESULT hr = directInput_->CreateDevice(
			GUID_SysMouse,
			mouse_.GetAddressOf(),
			nullptr);
		assert(SUCCEEDED(hr));

		hr = mouse_->SetDataFormat(&c_dfDIMouse2);
		assert(SUCCEEDED(hr));

		hr = mouse_->SetCooperativeLevel(
			hwnd,
			DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
		assert(SUCCEEDED(hr));
	}

	void Update() {

		HRESULT mouseResult = mouse_->Acquire();
		if (SUCCEEDED(mouseResult)) {
			mouseResult = mouse_->GetDeviceState(
				sizeof(DIMOUSESTATE2),
				&mouseState_);
		}
		if (FAILED(mouseResult)) {
			mouseState_ = {};
		}
	}

	bool IsKeyPressed(uint8_t keyNumber) {
		return key_[keyNumber] != 0;
	}

	bool IsKeyReleased(uint8_t keyNumber) {
		return key_[keyNumber] == 0;
	}

	bool IsKeyTriggered(uint8_t keyNumber) {
		return key_[keyNumber] != 0 && keyPre_[keyNumber] == 0;
	}

	bool IsKeyReleasedTriggered(uint8_t keyNumber) {
		return key_[keyNumber] == 0 && keyPre_[keyNumber] != 0;
	}

	void Finalize() {
		directInput_.Reset();
		keyboard_.Reset();
		mouse_.Reset();
	}

} // namespace Input

// ============================================================================
// 5. デバッグカメラの操作
// ============================================================================
namespace DebugCamera {
	// 使用するデータと関数の宣言


	void Initialize();

	void Update();

	// X,Y,Z軸回りのローカル回転角
	Matrix4x4 matRot_ = {};
	// ローカル座標
	Vector3 translation_ = { 0,0,-5 };
	// ビュー行列
	Matrix4x4 viewMatrix_ = {};
	// 射影行列
	Matrix4x4 projectionMatrix_ = {};

	const Matrix4x4& GetViewMatrix() {
		return viewMatrix_;
	}
	const Matrix4x4& GetProjectionMatrix() {
		return projectionMatrix_;
	}

	// 処理の実装

	void Initialize() {
		matRot_ = MakeIdentity4x4();
		viewMatrix_ = MakeIdentity4x4();

		projectionMatrix_ = MakePerspectiveFovMatrix(
			0.45f,
			1280.0f / 720.0f,
			0.1f,
			100.0f);
	}

	void Update() {
		float rotateX = 0.0f;
		float rotateY = 0.0f;
		const float rotateSpeed = 0.02f;

		//if (Input::IsKeyPressed(DIK_UP)) {
		//	rotateX += rotateSpeed;
		//}
		//if (Input::IsKeyPressed(DIK_DOWN)) {
		//	rotateX -= rotateSpeed;
		//}
		//if (Input::IsKeyPressed(DIK_LEFT)) {
		//	rotateY -= rotateSpeed;
		//}
		//if (Input::IsKeyPressed(DIK_RIGHT)) {
		//	rotateY += rotateSpeed;
		//}

		//const DIMOUSESTATE2& mouse = Input::GetMouseState();
		//if (mouse.rgbButtons[1] & 0x80) {
		//	const float mouseRotateSpeed = 0.005f;
		//	rotateX += mouse.lY * mouseRotateSpeed;
		//	rotateY += mouse.lX * mouseRotateSpeed;
		//}

		//const float zoomSpeed = 0.01f;
		//translation_.z += mouse.lZ * zoomSpeed;

		// 今回フレーム分の回転行列
		Matrix4x4 matRotDelta = MakeIdentity4x4();
		matRotDelta = Multiply(
			matRotDelta,
			MakeRotateXMatrix(rotateX));
		matRotDelta = Multiply(
			matRotDelta,
			MakeRotateYMatrix(rotateY));

		// これまでの回転へ今回の回転を追加
		matRot_ = Multiply(matRotDelta, matRot_);

		Matrix4x4 translationMatrix =
			MakeTranslateMatrix(translation_);

		Matrix4x4 cameraMatrix =
			Multiply(translationMatrix, matRot_);

		viewMatrix_ = Inverse(cameraMatrix);
	}

	void Finalize() {}

} // namespace DebugCamera

// ============================================================================
// 6. WAV音声の読み込みと再生
// ============================================================================
namespace Audio {
	// 使用するデータと関数の宣言

	struct SoundData {
		WAVEFORMATEX wfex{};
		BYTE* pBuffer = nullptr;
		unsigned int bufferSize = 0;
	};


	void Initialize();
	void Finalize();
	SoundData LoadWave(const char* filename);
	void Unload(SoundData* soundData);
	void PlayWave(const SoundData& soundData);

	Microsoft::WRL::ComPtr<IXAudio2> xAudio2_;
	IXAudio2MasteringVoice* masterVoice_ = nullptr;

	std::vector<IXAudio2SourceVoice*> sourceVoices;


	// 処理の実装


	namespace {
		struct ChunkHeader {
			char id[4];
			int32_t size;
		};

		struct RiffHeader {
			ChunkHeader chunk;
			char type[4];
		};

		struct FormatChunk {
			ChunkHeader chunk;
			WAVEFORMATEX fmt;
		};
	}


	void Initialize() {
		HRESULT hr = XAudio2Create(
			xAudio2_.GetAddressOf(), 0, XAUDIO2_DEFAULT_PROCESSOR);
		assert(SUCCEEDED(hr));

		hr = xAudio2_->CreateMasteringVoice(&masterVoice_);
		assert(SUCCEEDED(hr));
	}

	void Finalize() {
		// 音声バッファを解放する前に、再生中のボイスを破棄する。
		for (auto* voice : sourceVoices) { voice->DestroyVoice(); }
		sourceVoices.clear();
		if (masterVoice_) {
			masterVoice_->DestroyVoice();
			masterVoice_ = nullptr;
		}
		xAudio2_.Reset();
	}

	SoundData LoadWave(const char* filename) {
		std::ifstream file(filename, std::ios_base::binary);
		assert(file.is_open());

		RiffHeader riff{};
		file.read(reinterpret_cast<char*>(&riff), sizeof(riff));
		assert(strncmp(riff.chunk.id, "RIFF", 4) == 0);
		assert(strncmp(riff.type, "WAVE", 4) == 0);

		FormatChunk format{};
		file.read(reinterpret_cast<char*>(&format.chunk), sizeof(ChunkHeader));
		assert(strncmp(format.chunk.id, "fmt ", 4) == 0);
		assert(format.chunk.size <= sizeof(format.fmt));
		file.read(
			reinterpret_cast<char*>(&format.fmt),
			format.chunk.size);

		ChunkHeader data{};
		file.read(reinterpret_cast<char*>(&data), sizeof(data));
		if (strncmp(data.id, "JUNK", 4) == 0) {
			file.seekg(data.size, std::ios_base::cur);
			file.read(reinterpret_cast<char*>(&data), sizeof(data));
		}
		assert(strncmp(data.id, "data", 4) == 0);

		char* buffer = new char[data.size];
		file.read(buffer, data.size);
		file.close();

		SoundData soundData{};
		soundData.wfex = format.fmt;
		soundData.pBuffer = reinterpret_cast<BYTE*>(buffer);
		soundData.bufferSize = data.size;
		return soundData;
	}

	void Unload(SoundData* soundData) {
		if (!soundData) {
			return;
		}
		delete[] soundData->pBuffer;
		soundData->pBuffer = nullptr;
		soundData->bufferSize = 0;
		soundData->wfex = {};
	}

	void PlayWave(const SoundData& soundData) {
		assert(xAudio2_.Get());
		assert(soundData.pBuffer);

		IXAudio2SourceVoice* sourceVoice = nullptr;
		HRESULT hr = xAudio2_->CreateSourceVoice(
			&sourceVoice, &soundData.wfex);
		assert(SUCCEEDED(hr));

		sourceVoices.push_back(sourceVoice);
		XAUDIO2_BUFFER buffer{};
		buffer.pAudioData = soundData.pBuffer;
		buffer.AudioBytes = soundData.bufferSize;
		buffer.Flags = XAUDIO2_END_OF_STREAM;

		hr = sourceVoice->SubmitSourceBuffer(&buffer);
		assert(SUCCEEDED(hr));
		hr = sourceVoice->Start();
		assert(SUCCEEDED(hr));
	}

} // namespace Audio

// ============================================================================
// 7. シェーダーと描画パイプライン
// ============================================================================
// クラス化準備中の既存描画処理。次の段階で新クラスへ移植する。
// namespace LegacyObject3dCommon {
// 	// 使用するデータと関数の宣言
//     DirectXCommon* dxCommon_ = nullptr;
//
// 	void Initialize(DirectXCommon* dxCommon);
// 	void SetupDraw(ID3D12GraphicsCommandList* commandList);
//
// 	void CreateRootSignature(ID3D12Device* device);
// 	void CreateGraphicsPipeline(ID3D12Device* device);
//
// 	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
// 	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_;
//
//
// 	// 処理の実装
//
// 	void Initialize(DirectXCommon* dxCommon) {
//         dxCommon_ = dxCommon;
//         ID3D12Device* device = dxCommon->GetDevice();
//
//         CreateRootSignature(device);
// 		CreateGraphicsPipeline(device);
// 	}
//
// 	void SetupDraw(
// 		ID3D12GraphicsCommandList* commandList) {
// 		commandList->SetGraphicsRootSignature(rootSignature_.Get());
// 		commandList->SetPipelineState(graphicsPipelineState_.Get());
// 		commandList->IASetPrimitiveTopology(
// 			D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
// 	}
//
// 	void CreateRootSignature(ID3D12Device* device) {
// 		D3D12_DESCRIPTOR_RANGE descriptorRange{};
// 		descriptorRange.BaseShaderRegister = 0;
// 		descriptorRange.NumDescriptors = 1;
// 		descriptorRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
// 		descriptorRange.OffsetInDescriptorsFromTableStart =
// 			D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
//
// 		D3D12_STATIC_SAMPLER_DESC staticSampler{};
// 		staticSampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
// 		staticSampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
// 		staticSampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
// 		staticSampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
// 		staticSampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
// 		staticSampler.MaxLOD = D3D12_FLOAT32_MAX;
// 		staticSampler.ShaderRegister = 0;
// 		staticSampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
//
// 		D3D12_ROOT_PARAMETER rootParameters[4]{};
// 		rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
// 		rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
// 		rootParameters[0].Descriptor.ShaderRegister = 0;
// 		rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
// 		rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
// 		rootParameters[1].Descriptor.ShaderRegister = 0;
// 		rootParameters[2].ParameterType =
// 			D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
// 		rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
// 		rootParameters[2].DescriptorTable.pDescriptorRanges = &descriptorRange;
// 		rootParameters[2].DescriptorTable.NumDescriptorRanges = 1;
// 		rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
// 		rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
// 		rootParameters[3].Descriptor.ShaderRegister = 1;
//
// 		D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
// 		rootSignatureDesc.Flags =
// 			D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
// 		rootSignatureDesc.pParameters = rootParameters;
// 		rootSignatureDesc.NumParameters = _countof(rootParameters);
// 		rootSignatureDesc.pStaticSamplers = &staticSampler;
// 		rootSignatureDesc.NumStaticSamplers = 1;
//
// 		Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob;
// 		Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;
// 		HRESULT hr = D3D12SerializeRootSignature(
// 			&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1,
// 			&signatureBlob, &errorBlob);
// 		if (FAILED(hr)) {
// 			if (errorBlob) {
// 				OutputDebugStringA(
// 					reinterpret_cast<const char*>(errorBlob->GetBufferPointer()));
// 			}
// 			assert(false);
// 		}
// 		hr = device->CreateRootSignature(
// 			0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(),
// 			IID_PPV_ARGS(&rootSignature_));
// 		assert(SUCCEEDED(hr));
// 	}
//
// 	void CreateGraphicsPipeline(ID3D12Device* device) {
// 		D3D12_INPUT_ELEMENT_DESC inputElements[] = {
// 			{"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
// 			 D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
// 			{"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
// 			 D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
// 			{"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
// 			 D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
// 		};
// 		D3D12_INPUT_LAYOUT_DESC inputLayout{
// 			inputElements, _countof(inputElements) };
//
// 		D3D12_BLEND_DESC blendDesc{};
// 		blendDesc.RenderTarget[0].RenderTargetWriteMask =
// 			D3D12_COLOR_WRITE_ENABLE_ALL;
// 		D3D12_RASTERIZER_DESC rasterizerDesc{};
// 		rasterizerDesc.CullMode = D3D12_CULL_MODE_BACK;
// 		rasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;
// 		D3D12_DEPTH_STENCIL_DESC depthStencilDesc{};
// 		depthStencilDesc.DepthEnable = true;
// 		depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
// 		depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
//
// 		auto vertexShader = dxCommon_->CompileShader(
// 			L"Resources/shaders/Object3d.VS.hlsl", L"vs_6_0");
// 		auto pixelShader = dxCommon_->CompileShader(
// 			L"Resources/shaders/Object3d.PS.hlsl", L"ps_6_0");
// 		D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineDesc{};
// 		pipelineDesc.pRootSignature = rootSignature_.Get();
// 		pipelineDesc.InputLayout = inputLayout;
// 		pipelineDesc.VS = {
// 			vertexShader->GetBufferPointer(), vertexShader->GetBufferSize() };
// 		pipelineDesc.PS = {
// 			pixelShader->GetBufferPointer(), pixelShader->GetBufferSize() };
// 		pipelineDesc.BlendState = blendDesc;
// 		pipelineDesc.RasterizerState = rasterizerDesc;
// 		pipelineDesc.DepthStencilState = depthStencilDesc;
// 		pipelineDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
// 		pipelineDesc.NumRenderTargets = 1;
// 		pipelineDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
// 		pipelineDesc.PrimitiveTopologyType =
// 			D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
// 		pipelineDesc.SampleDesc.Count = 1;
// 		pipelineDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;
// 		HRESULT hr = device->CreateGraphicsPipelineState(
// 			&pipelineDesc, IID_PPV_ARGS(&graphicsPipelineState_));
// 		assert(SUCCEEDED(hr));
// 	}
//
// 	void Finalize() {
//
// 		rootSignature_.Reset();
// 		graphicsPipelineState_.Reset();
// 	}
//
// } // namespace LegacyObject3dCommon

// ============================================================================
// 8. テクスチャの読み込みと転送
// ============================================================================
//namespace TextureManager {
//	// 使用するデータと関数の宣言
//    DirectXCommon* dxCommon_ = nullptr;
//
//	using TextureHandle = uint32_t;
//
//	void Initialize(DirectXCommon* dxCommon);
//	TextureHandle Load(const std::string& filePath);
//	void ReleaseUploadResources();
//	void Finalize();
//	void SetDescriptorHeap(ID3D12GraphicsCommandList* commandList);
//
//	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(TextureHandle handle);
//
//
//	struct TextureData {
//		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
//		Microsoft::WRL::ComPtr<ID3D12Resource> uploadResource;
//		D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle{};
//	};
//
//	ID3D12Device* device_ = nullptr;
//	ID3D12GraphicsCommandList* commandList_ = nullptr;
//	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> srvDescriptorHeap_;
//	std::vector<TextureData> textures_;
//
//	ID3D12DescriptorHeap* GetDescriptorHeap() {
//		return srvDescriptorHeap_.Get();
//	}
//
//	// 処理の実装
//
//
//	void Initialize(DirectXCommon* dxCommon) {
//		dxCommon_ = dxCommon;
//        device_ = dxCommon->GetDevice();
//		commandList_ = dxCommon->GetCommandList();
//		srvDescriptorHeap_ = dxCommon->GetSrvDescriptorHeap();
//		textures_.resize(1); // 0番はImGui用に予約する。
//	}
//
//	TextureHandle Load(
//		const std::string& filePath) {
//        DirectX::ScratchImage mipImages = DirectXCommon::LoadTexture(filePath);
//
//		TextureData texture;
//		texture.resource = dxCommon_->CreateTextureResource(mipImages.GetMetadata());
//        texture.uploadResource = dxCommon_->UploadTextureData(texture.resource, mipImages);
//
//		const TextureHandle handle = static_cast<TextureHandle>(textures_.size());
//		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = dxCommon_->GetSRVCPUDescriptorHandle(handle);
//        texture.gpuHandle = dxCommon_->GetSRVGPUDescriptorHandle(handle);
//		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
//		srvDesc.Format = mipImages.GetMetadata().format;
//		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
//		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
//		srvDesc.Texture2D.MipLevels =
//			static_cast<UINT>(mipImages.GetMetadata().mipLevels);
//		device_->CreateShaderResourceView(
//			texture.resource.Get(), &srvDesc, cpuHandle);
//		textures_.push_back(std::move(texture));
//		return handle;
//	}
//
//	void ReleaseUploadResources() {
//		for (auto& texture : textures_) {
//			texture.uploadResource.Reset();
//		}
//	}
//
//	void Finalize() {
//		textures_.clear();
//		srvDescriptorHeap_.Reset();
//		commandList_ = nullptr;
//		device_ = nullptr;
//	}
//
//	void SetDescriptorHeap(
//		ID3D12GraphicsCommandList* commandList) {
//		ID3D12DescriptorHeap* heaps[] = { srvDescriptorHeap_.Get() };
//		commandList->SetDescriptorHeaps(1, heaps);
//	}
//
//	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(
//		TextureHandle handle) {
//		assert(handle > 0 && handle < textures_.size());
//		return textures_[handle].gpuHandle;
//	}
//
//} // namespace TextureManager

// ============================================================================
// 9. 3Dモデルの読み込み・更新・描画
// ============================================================================
// 現在のモデル表示を維持するための既存処理。
// namespace LegacyObject3d {
// 	// 使用するデータと関数の宣言
//     DirectXCommon* dxCommon_ = nullptr;
// 	ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);
//
// 	MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);
//
//
// 	void Initialize(DirectXCommon* dxCommon);
// 	void Update(const Matrix4x4& viewProjectionMatrix);
// 	void Draw(
// 		ID3D12GraphicsCommandList* commandList,
// 		D3D12_GPU_DESCRIPTOR_HANDLE textureHandle,
// 		D3D12_GPU_VIRTUAL_ADDRESS lightAddress);
// 	void Reset();
//
//
// 	void CreateModelVertices();
//
// 	uint32_t vertexCount_ = 0;
//
// 	Transform transform_{};
// 	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
// 	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
// 	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
// 	Material* materialData_ = nullptr;
// 	Microsoft::WRL::ComPtr<ID3D12Resource> transformationResource_;
// 	TransformationMatrix* transformationData_ = nullptr;
//
// 	std::string textureFilePath_;
//
// 	Transform& GetTransform() { return transform_; }
// 	Material& GetMaterial() { return *materialData_; }
// 	const std::string& GetTextureFilePath() {
// 		return textureFilePath_;
// 	}
//
// 	// 処理の実装
//
//
// 	ModelData LoadObjFile(
// 		const std::string& directoryPath,
// 		const std::string& filename) {
//
// 		ModelData modelData;
// 		std::vector<Vector4> positions;
// 		std::vector<Vector3> normals;
// 		std::vector<Vector2> texcoords;
// 		std::string line;
//
// 		std::ifstream file(directoryPath + "/" + filename);
// 		assert(file.is_open());
//
// 		while (std::getline(file, line)) {
// 			std::string identifier;
// 			std::istringstream s(line);
// 			s >> identifier;
//
// 			if (identifier == "v") {
// 				Vector4 position;
// 				s >> position.x >> position.y >> position.z;
// 				position.x *= -1.0f;
// 				position.w = 1.0f;
// 				positions.push_back(position);
//
// 			} else if (identifier == "vt") {
// 				Vector2 texcoord;
// 				s >> texcoord.x >> texcoord.y;
// 				texcoord.y = 1.0f - texcoord.y;
// 				texcoords.push_back(texcoord);
//
// 			} else if (identifier == "vn") {
// 				Vector3 normal;
// 				s >> normal.x >> normal.y >> normal.z;
// 				normal.x *= -1.0f;
// 				normals.push_back(normal);
//
// 			} else if (identifier == "f") {
// 				VertexData triangle[3];
// 				for (uint32_t faceVertex = 0;
// 					faceVertex < 3;
// 					++faceVertex) {
//
// 					std::string vertexDefinition;
// 					s >> vertexDefinition;
//
// 					std::istringstream v(vertexDefinition);
// 					uint32_t elementIndices[3];
//
// 					for (uint32_t element = 0;
// 						element < 3;
// 						++element) {
//
// 						std::string index;
// 						std::getline(v, index, '/');
// 						elementIndices[element] = std::stoi(index);
// 					}
//
// 					const Vector4 position =
// 						positions[elementIndices[0] - 1];
// 					const Vector2 texcoord =
// 						texcoords[elementIndices[1] - 1];
// 					const Vector3 normal =
// 						normals[elementIndices[2] - 1];
//
// 					triangle[faceVertex] = {
// 						position,
// 						texcoord,
// 						normal,
// 					};
//
// 				}
// 				modelData.vertices.push_back(triangle[2]);
// 				modelData.vertices.push_back(triangle[1]);
// 				modelData.vertices.push_back(triangle[0]);
// 			} else if (identifier == "mtllib") {
// 				// materialTemplateLibraryファイルの名前を取得する
// 				std::string materialFilename;
// 				s >> materialFilename;
// 				// 基本的にobjファイルと同一階層にmtlは存在させるので、ディレクトリ名とファイル名を渡す
// 				modelData.material = LoadMaterialTemplateFile(directoryPath, materialFilename);
// 			}
// 		}
//
// 		return modelData;
// 	}
//
// 	MaterialData LoadMaterialTemplateFile(
// 		const std::string& directoryPath,
// 		const std::string& filename) {
// 		MaterialData materialData; // 構造するMaterialData
// 		std::string line; // ファイルから読み込んだ1行を格納するもの
// 		std::ifstream file(directoryPath + "/" + filename); // ファイルを開く
// 		assert(file.is_open()); // とりあえず開けなかったら止める
//
// 		while (std::getline(file, line)) {
// 			std::string identifier;
// 			std::istringstream s(line);
// 			s >> identifier;
//
// 			// identifierに応じた処理
// 			if (identifier == "map_Kd") {
// 				std::string textureFilename;
// 				s >> textureFilename;
// 				// 連結してファイルパスにする
// 				materialData.textureFilePath = directoryPath + "/" + textureFilename;
// 			}
// 		}
//
// 		return materialData;
// 	}
//
// 	void Initialize(DirectXCommon* dxCommon) {
//         dxCommon_ = dxCommon;
// 		CreateModelVertices();
//
// 		materialResource_ = dxCommon_->CreateBufferResource(sizeof(Material));
// 		HRESULT hr = materialResource_->Map(
// 			0, nullptr, reinterpret_cast<void**>(&materialData_));
// 		assert(SUCCEEDED(hr));
//
// 		transformationResource_ =
// 			dxCommon_->CreateBufferResource(sizeof(TransformationMatrix));
// 		hr = transformationResource_->Map(
// 			0, nullptr, reinterpret_cast<void**>(&transformationData_));
// 		assert(SUCCEEDED(hr));
//
// 		Reset();
// 	}
//
// 	void Update(const Matrix4x4& viewProjectionMatrix) {
// 		const Matrix4x4 worldMatrix = MakeAffineMatrix(
// 			transform_.scale, transform_.rotate, transform_.translate);
// 		transformationData_->WVP = Multiply(worldMatrix, viewProjectionMatrix);
// 		transformationData_->World = worldMatrix;
// 	}
//
// 	void Draw(
// 		ID3D12GraphicsCommandList* commandList,
// 		D3D12_GPU_DESCRIPTOR_HANDLE textureHandle,
// 		D3D12_GPU_VIRTUAL_ADDRESS lightAddress) {
// 		commandList->SetGraphicsRootConstantBufferView(
// 			0, materialResource_->GetGPUVirtualAddress());
// 		commandList->SetGraphicsRootConstantBufferView(3, lightAddress);
// 		commandList->SetGraphicsRootDescriptorTable(2, textureHandle);
// 		commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
// 		commandList->SetGraphicsRootConstantBufferView(
// 			1, transformationResource_->GetGPUVirtualAddress());
// 		commandList->DrawInstanced(vertexCount_, 1, 0, 0);
// 	}
//
// 	void Reset() {
// 		transform_ = {
// 			{0.5f, 0.5f, 0.5f},
// 			{0.0f, 0.0f, 0.0f},
// 			{0.0f, 0.0f, 0.0f},
// 		};
// 		materialData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
// 		materialData_->enableLighting = true;
// 		materialData_->uvTransform = MakeIdentity4x4();
// 		transformationData_->WVP = MakeIdentity4x4();
// 		transformationData_->World = MakeIdentity4x4();
// 	}
//
// 	void CreateModelVertices() {
// 		// OBJファイルから頂点情報を読み込む
// 		const ModelData modelData =
// 			LoadObjFile("Resources", "axis.obj");
// 		textureFilePath_ = modelData.material.textureFilePath;
// 		// 読み込んだ頂点数を保存する
// 		vertexCount_ =
// 			static_cast<uint32_t>(modelData.vertices.size());
//
// 		// 頂点バッファを作成する
// 		const size_t vertexBufferSize =
// 			sizeof(VertexData) * modelData.vertices.size();
//
// 		vertexResource_ =
// 			dxCommon_->CreateBufferResource(vertexBufferSize);
//
// 		// 頂点バッファビューを設定する
// 		vertexBufferView_.BufferLocation =
// 			vertexResource_->GetGPUVirtualAddress();
//
// 		vertexBufferView_.SizeInBytes =
// 			static_cast<UINT>(vertexBufferSize);
//
// 		vertexBufferView_.StrideInBytes =
// 			sizeof(VertexData);
//
// 		// 頂点バッファへモデルの頂点データをコピーする
// 		VertexData* vertexData = nullptr;
//
// 		const HRESULT hr = vertexResource_->Map(
// 			0,
// 			nullptr,
// 			reinterpret_cast<void**>(&vertexData));
//
// 		assert(SUCCEEDED(hr));
//
// 		std::memcpy(
// 			vertexData,
// 			modelData.vertices.data(),
// 			vertexBufferSize);
// 	}
//
// 	void Finalize() {
// 		vertexResource_.Reset();
// 		materialResource_.Reset();
// 		transformationResource_.Reset();
// 	}
//
// } // namespace LegacyObject3d

// ============================================================================
// 10. 2Dスプライトの更新と描画
// ============================================================================
namespace LegacySprite {
	// 使用するデータと関数の宣言
    DirectXCommon* dxCommon_ = nullptr;

	void Initialize(DirectXCommon* dxCommon);
	void Update(float screenWidth, float screenHeight);
	void Draw(
		ID3D12GraphicsCommandList* commandList,
		D3D12_GPU_DESCRIPTOR_HANDLE textureHandle);
	void Reset();

	Transform transform_{};
	Transform uvTransform_{};
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationResource_;
	TransformationMatrix* transformationData_ = nullptr;


	Transform& GetTransform() { return transform_; }
	Transform& GetUVTransform() { return uvTransform_; }
	Material& GetMaterial() { return *materialData_; }

	// 処理の実装


	void Initialize(DirectXCommon* dxCommon) {
        dxCommon_ = dxCommon;
	}

	void Update(float screenWidth, float screenHeight) {

	}

	void Draw(
		ID3D12GraphicsCommandList* commandList,
		D3D12_GPU_DESCRIPTOR_HANDLE textureHandle) {
		
	}

	void Reset() {
		
	}

	void Finalize() {
		vertexResource_.Reset();
		indexResource_.Reset();
		materialResource_.Reset();
		transformationResource_.Reset();
	}

} // namespace LegacySprite

// ============================================================================
// 11. 平行光源の設定
// ============================================================================
namespace DirectionalLight {
	// 使用するデータと関数の宣言

	void Initialize(DirectXCommon* dxCommon);
	void Reset();


	Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
	DirectionalLightData* data_ = nullptr;

	DirectionalLightData& GetData() { return *data_; }
	D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddress() {
		return resource_->GetGPUVirtualAddress();
	}

	// 処理の実装


	void Initialize(DirectXCommon* dxCommon) {
        resource_ = dxCommon->CreateBufferResource(sizeof(DirectionalLightData));
        HRESULT hr;

		hr = resource_->Map(0, nullptr, reinterpret_cast<void**>(&data_));
		assert(SUCCEEDED(hr));
		Reset();
	}

	void Reset() {
		data_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
		data_->direction = { 0.0f, -1.0f, 0.0f };
		data_->intensity = 1.0f;
	}

	void Finalize() {
		resource_.Reset();
	}

} // namespace DirectionalLight

// ============================================================================
// 12. ゲーム全体の処理（初期化 → 更新 → 描画 → 終了）
// ============================================================================
namespace Game {

	// 3D共通部は基盤、個々のオブジェクトはシーンが所有する。
	Object3dCommon* object3dCommon = nullptr;
	Object3d* object3d = nullptr;
	// 2つの配置で異なるモデルを使う。モデルはModelManager側で所有する。
	Object3d* object3d2 = nullptr;
	// ModelCommonの所有権はModelManagerへ移管。
	Model* model = nullptr;

	// 入力クラスのポインタ
	Input* input = nullptr;
	// ウィンドウクラスのポインタ
	WinApp* winApp = nullptr;
    DirectXCommon* dxCommon = nullptr;

	// SRV管理
	SrvManager* srvManager = nullptr;

	Audio::SoundData soundData{};

	// スプライト共通部
	SpriteCommon* spriteCommon = nullptr;

	// スプライト1枚分
	// 複数枚のスプライトを管理
	std::vector<Sprite*> sprites;

	// 操作対象のスプライトを参照する借用ポインタ
	Sprite* sprite = nullptr;

	TextureManager::TextureHandle uvCheckerTexture = 0;
	TextureManager::TextureHandle monsterBallTexture = 0;
	Transform cameraTransform{
		{1.0f, 1.0f, 1.0f},
		{0.0f, 0.0f, 0.0f},
		{0.0f, 0.0f, -5.0f},
	};
	bool useDebugCamera = true;
	bool useMonsterBall = false;

	void Initialize();
	void Update();
	void Draw();
	void Finalize();
	void Run() {
        // 先に生成し、全リソースの解放後にデストラクタで検査する。
        D3DResourceLeakChecker leakChecker;
		Initialize();

		while (true) {
			// 終了メッセージを受け取ったらゲームループを抜ける。
			if (winApp->ProcessMessage()) {
				break;
			}
			Update();
			Draw();
		}

		Finalize();
		// 描画リソース → 入力 → DirectX → ウィンドウの順で破棄する。
		DirectionalLight::Finalize();
		// LegacyObject3d::Finalize(); // Object3dのComPtrによる解放へ移植済み。
	
		// 旧共通部の解放は不要。新クラスのComPtrが解放する。
		// LegacyObject3dCommon::Finalize();

		for (Sprite*& currentSprite : sprites) {
			delete currentSprite;
			currentSprite = nullptr;
		}
		sprites.clear();

		sprite = nullptr;

		// スプライト共通部の解放
		delete spriteCommon;
		spriteCommon = nullptr;

		// テクスチャマネージャの終了
		TextureManager::Finalize();

		// 借用先が生存している間に、個々のオブジェクトから逆順に解放。
		delete object3d2;
		object3d2 = nullptr;
		delete object3d;
		object3d = nullptr;
		// 借り手を解放してからモデルと共通部を解放する。
		// modelは借用ポインタ。モデル本体はマネージャがまとめて解放する。
		model = nullptr;
		ModelManager::Finalize();
		delete object3dCommon;
		object3dCommon = nullptr;

		// SRV管理の解放
		delete srvManager;
		srvManager = nullptr;

		// DirectX基盤の終了
		dxCommon->Finalize();
        delete dxCommon;
        dxCommon = nullptr;

		// WindowsAPIの終了と解放
		winApp->Finalize();
		delete winApp;
		winApp = nullptr;


	}

	// 起動時に一度だけ実行。ウィンドウ・入力・GPU・描画用データを準備する。
	void Initialize() {

		// WindowsAPIの初期化
		winApp = new WinApp();
		winApp->Initialize();
		// 入力クラスの生成と初期化
		input = new Input();
		input->Initialize(winApp);
		dxCommon = new DirectXCommon();

		// DirectX基盤の初期化
		dxCommon->Initialize(winApp);

		// SRV管理の生成と初期化
		srvManager = new SrvManager();
		srvManager->Initialize(dxCommon);

		// 共通SRV管理を借りてImGuiを初期化
		ImGuiManager::Initialize(winApp, dxCommon, srvManager);

		// 3D共通部を先に初期化し、DirectX基盤を貸し出す。
		object3dCommon = new Object3dCommon();
		object3dCommon->Initialize(dxCommon);
		// モデルマネージャが共通部を所有し、基盤の初期化後に生成する。
		ModelManager::GetInstance()->Initialize(dxCommon);

		// スプライト共通部の生成と初期化
		spriteCommon = new SpriteCommon();
		spriteCommon->Initialize(dxCommon);

		// XAudioエンジンのインスタンスを生成
		Audio::Initialize();
		// マスターボイスはAudio::Initialize内で生成済み。

		// 音声データを読み込む
		soundData =
			Audio::LoadWave("Resources/fanfare.wav");
		// 旧共通部の初期化はObject3dCommonへ移植済み。
		// LegacyObject3dCommon::Initialize(dxCommon);
		// テクスチャマネージャの初期化
		TextureManager::GetInstance()->Initialize(dxCommon,srvManager);
		// LegacyObject3d::Initialize(dxCommon); // 新クラスの初期化へ移植済み。

		// 初期シーンで使用する3Dオブジェクトの生成と初期化。
		// 06_03: モデル読み込み・バッファ作成・テクスチャ登録を行う。
		object3d = new Object3d();
		object3d->Initialize(object3dCommon);
		// 見た目を一括管理へ登録し、各配置から借りる。
		// 複数のOBJを一括登録し、ファイル名で使い分ける。
		ModelManager::GetInstance()->LoadModel("plane.obj");
		ModelManager::GetInstance()->LoadModel("axis.obj");
		model = ModelManager::GetInstance()->FindModel("plane.obj");
		object3d->SetModel("plane.obj");
		object3d2 = new Object3d();
		object3d2->Initialize(object3dCommon);
		object3d2->SetModel("axis.obj");
		object3d2->SetTranslate({3.0f, 0.0f, 0.0f});
		object3d2->SetRotate({0.0f, 0.0f, 0.3f});
		
		DirectionalLight::Initialize(dxCommon);
		DebugCamera::Initialize();

		// スプライトと3Dモデルで使用する画像を読み込む
		TextureManager* textureManager = TextureManager::GetInstance();

		textureManager->LoadTexture("Resources/uvChecker.png");
		textureManager->LoadTexture("Resources/monsterBall.png");
		textureManager->LoadTexture(model->GetTextureFilePath());

		// 3Dモデルの描画で使用するテクスチャ番号
		uvCheckerTexture =
			textureManager->GetSrvIndex(
				"Resources/uvChecker.png");

		monsterBallTexture =
			textureManager->GetSrvIndex(
				model->GetTextureFilePath());

		// 新しいスプライトクラスの生成と初期化
		for (uint32_t i = 0; i < 5; ++i) {
			// 偶数番目と奇数番目で画像を使い分ける
			const std::string textureFilePath =
				(i % 2 == 0)
				? "Resources/uvChecker.png"
				: "Resources/monsterBall.png";

			Sprite* newSprite = new Sprite();
			newSprite->Initialize(spriteCommon, textureFilePath);

			// 重ならないように配置
			newSprite->SetPosition({
				20.0f + 240.0f * static_cast<float>(i),
				100.0f
				});
			newSprite->SetSize({ 200.0f, 120.0f });

			// 画像の左半分と右半分を交互に切り取る
			const Vector2 imageSize = newSprite->GetTextureSize();

			newSprite->SetTextureLeftTop({
				(i % 2 == 0) ? 0.0f : imageSize.x * 0.5f,
				0.0f
				});

			newSprite->SetTextureSize({
				imageSize.x * 0.5f,
				imageSize.y
				});

			sprites.push_back(newSprite);
		}

		// ImGuiでは先頭のスプライトを操作
		sprite = sprites.front();

		// 転送コマンドを実行し、GPUの完了を待つ
		dxCommon->ExecuteCommandListAndWait();

		// 転送完了後に中間リソースを解放
		TextureManager::GetInstance()->ReleaseUploadResources();

	}

	// 毎フレーム実行。入力と設定画面を反映し、描画用の行列を更新する。
	void Update() {
		// 入力の更新
		input->Update();
		DebugCamera::Update();

		if (input->TriggerKey(DIK_0)) {
			OutputDebugStringW(L"0キーを押した瞬間\n");
		}

#ifdef USE_IMGUI
		ImGuiManager::Begin();
        // 07_04: デモから各ウィジェットの使い方を確認できるようにする
        static bool showDemoWindow = false;
        static bool showHelloWindow = false;
        static bool showFirstTool = false;

		ImGui::Begin("Settings");
        // 練習用ウィンドウは必要なものだけ表示
        ImGui::Checkbox("Show Demo Window", &showDemoWindow);
        ImGui::Checkbox("Hello, world!", &showHelloWindow);
        ImGui::Checkbox("My First Tool", &showFirstTool);


		// 06_03ではObject3d内のカメラを使用する。
		ImGui::DragFloat3("Camera Position##Object3d", &object3d->GetCameraTransform().translate.x, 0.1f);
		ImGui::DragFloat3("Camera Rotation##Object3d", &object3d->GetCameraTransform().rotate.x, 0.01f);

		if (ImGui::Button("Play Sound")) {
			Audio::PlayWave(soundData);
		}

		if (ImGui::CollapsingHeader(
			"Sphere", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::DragFloat3(
				"Translate##Sphere",
				&object3d->GetTransform().translate.x,
				0.01f);
			ImGui::DragFloat3(
				"Rotate##Sphere",
				&object3d->GetTransform().rotate.x,
				0.01f);
			ImGui::DragFloat3(
				"Scale##Sphere",
				&object3d->GetTransform().scale.x,
				0.01f);
			ImGui::ColorEdit4(
				"Color##Sphere",
				&model->GetMaterial().color.x);
			bool lighting =
				model->GetMaterial().enableLighting != 0;
			if (ImGui::Checkbox("Enable Lighting##Sphere", &lighting)) {
				model->GetMaterial().enableLighting = lighting ? 1 : 0;
			}
			// ImGui::Checkbox("Use Monster Ball", &useMonsterBall); // 画像はMTLの指定を使用。
		}

		ImGui::Separator();
		if (ImGui::CollapsingHeader("Sprite")) {
			// 座標の調整
			Vector2 position = sprite->GetPosition();
			if (ImGui::SliderFloat2("Position##Sprite", &position.x,
				0.0f, static_cast<float>(WinApp::kClientWidth))) {
				sprite->SetPosition(position);
			}

			// 回転角の調整
			float rotation = sprite->GetRotation();
			if (ImGui::SliderAngle("Rotation##Sprite", &rotation)) {
				sprite->SetRotation(rotation);
			}

			// 色の調整
			Vector4 color = sprite->GetColor();
			if (ImGui::ColorEdit4("Color##Sprite", &color.x)) {
				sprite->SetColor(color);
			}

			// 表示サイズの調整
			Vector2 size = sprite->GetSize();
			if (ImGui::DragFloat2("Size##Sprite", &size.x, 1.0f)) {
				sprite->SetSize(size);
			}
			ImGui::DragFloat2(
				"UV Translate##Sprite",
				&sprite->GetUVTransform().translate.x,
				0.01f,
				-10.0f,
				10.0f);
			ImGui::DragFloat2(
				"UV Scale##Sprite",
				&sprite->GetUVTransform().scale.x,
				0.01f,
				-10.0f,
				10.0f);
			ImGui::SliderAngle(
				"UV Rotate##Sprite",
				&sprite->GetUVTransform().rotate.z);
			bool lighting =
				sprite->GetMaterial().enableLighting != 0;
			if (ImGui::Checkbox("Enable Lighting##Sprite", &lighting)) {
				sprite->GetMaterial().enableLighting = lighting ? 1 : 0;
			}
			// アンカーポイント
			Vector2 anchorPoint = sprite->GetAnchorPoint();
			if (ImGui::SliderFloat2(
				"Anchor Point##Sprite", &anchorPoint.x, 0.0f, 1.0f)) {
				sprite->SetAnchorPoint(anchorPoint);
			}

			// 左右反転
			bool isFlipX = sprite->GetIsFlipX();
			if (ImGui::Checkbox("Flip X##Sprite", &isFlipX)) {
				sprite->SetIsFlipX(isFlipX);
			}

			// 上下反転
			bool isFlipY = sprite->GetIsFlipY();
			if (ImGui::Checkbox("Flip Y##Sprite", &isFlipY)) {
				sprite->SetIsFlipY(isFlipY);
			}

			// 切り取り開始位置
			Vector2 textureLeftTop = sprite->GetTextureLeftTop();
			if (ImGui::DragFloat2(
				"Texture Left Top##Sprite", &textureLeftTop.x, 1.0f)) {
				sprite->SetTextureLeftTop(textureLeftTop);
			}

			// 切り取りサイズ
			Vector2 textureSize = sprite->GetTextureSize();
			if (ImGui::DragFloat2(
				"Texture Size##Sprite", &textureSize.x, 1.0f)) {
				sprite->SetTextureSize(textureSize);
			}
		}

		ImGui::Separator();
		if (ImGui::CollapsingHeader(
			"Directional Light", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::ColorEdit4(
				"Color##Light",
				&object3d->GetDirectionalLight().color.x);
			ImGui::DragFloat3(
				"Direction##Light",
				&object3d->GetDirectionalLight().direction.x,
				0.01f,
				-1.0f,
				1.0f);
			ImGui::DragFloat(
				"Intensity##Light",
				&object3d->GetDirectionalLight().intensity,
				0.01f,
				0.0f,
				10.0f);
		}

		if (ImGui::Button("Reset")) {
			object3d->Reset();
			model->Reset();
			ModelManager::GetInstance()->FindModel("axis.obj")->Reset();
			object3d2->Reset();
			object3d2->SetTranslate({3.0f, 0.0f, 0.0f});
			object3d2->SetRotate({0.0f, 0.0f, 0.3f});
			sprite->Reset();
			DirectionalLight::Reset();
		}
		ImGui::End();

        // 資料のHello, world: ウィンドウとスライダーの基本
        if (showHelloWindow) {
            ImGui::Begin("Hello, world!", &showHelloWindow);
            ImGui::Text("This is some useful text.");
            static float value = 0.0f;
            ImGui::SliderFloat("float", &value, 0.0f, 1.0f);
            ImGui::Text("Application average %.3f ms/frame (%.1f FPS)",
                1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);
            ImGui::End();
        }
        // 資料のMy First Tool: 色編集と折れ線グラフの練習
        if (showFirstTool) {
            ImGui::Begin("My First Tool", &showFirstTool);
            static ImVec4 color(0.4f, 0.7f, 0.0f, 1.0f);
            ImGui::ColorEdit4("Color", &color.x);
            const float samples[] = {0.0f, 0.5f, 1.0f, 0.5f, 0.0f};
            ImGui::PlotLines("Frame Times", samples, 5);
            ImGui::Text("Sprite controls are in Settings > Sprite.");
            ImGui::End();
        }
        // BeginとEndの間にデモを追加する（資料9ページ）
        if (showDemoWindow) {
            ImGui::ShowDemoWindow(&showDemoWindow);
        }
		ImGuiManager::End();
#endif

// 		const Matrix4x4 cameraMatrix = MakeAffineMatrix(
// 			cameraTransform.scale,
// 			cameraTransform.rotate,
// 			cameraTransform.translate);
// 		const Matrix4x4 viewMatrix = Inverse(cameraMatrix);
// 		const Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(
// 			0.45f,
// 			static_cast<float>(WinApp::kClientWidth) / WinApp::kClientHeight,
// 			0.1f,
// 			100.0f);
// 		const Matrix4x4 viewProjectionMatrix =
// 			useDebugCamera
// 			? Multiply(
// 				DebugCamera::GetViewMatrix(),
// 				DebugCamera::GetProjectionMatrix())
// 			: Multiply(viewMatrix, projectionMatrix);
// 		LegacyObject3d::Update(viewProjectionMatrix);
		// 06_03: カメラと座標変換行列はObject3d自身で更新する。
		object3d->Update();
		// 共有モデルでも座標変換用のバッファは配置ごとに独立する。
		object3d2->GetCameraTransform() = object3d->GetCameraTransform();
		object3d2->Update();
		// 全スプライトを更新
		for (Sprite* currentSprite : sprites) {
			currentSprite->Update(
				static_cast<float>(WinApp::kClientWidth),
				static_cast<float>(WinApp::kClientHeight));
		}
	}

	// 毎フレーム実行。3Dモデル → スプライト → ImGuiの順に描画する。
	void Draw() {
		ID3D12GraphicsCommandList* commandList =
			dxCommon->GetCommandList();
		dxCommon->PreDraw();
		// SRVマネージャが所有するヒープを設定
		srvManager->PreDraw();
		// 3D全体の描画ルールを設定してから個々のモデルを描画する。
		object3dCommon->SetupDraw();

// 		const auto sphereTexture =
// 			TextureManager::GetInstance()->GetSrvHandleGPU(
// 				useMonsterBall
// 				? monsterBallTexture
// 				: uvCheckerTexture);
// 		LegacyObject3d::Draw(
// 			commandList,
// 			sphereTexture,
// 			DirectionalLight::GetGPUVirtualAddress());
//
		// テクスチャと平行光源もObject3d内部のデータを使って描画する。
		object3d->Draw();
		object3d2->Draw();
		// スプライト共通の描画設定
		spriteCommon->SetupDraw();

		// 共有シェーダーが使用する光源を設定
		commandList->SetGraphicsRootConstantBufferView(
			3, DirectionalLight::GetGPUVirtualAddress());

		// スプライト1枚を描画
// 管理している全スプライトを描画
		for (Sprite* currentSprite : sprites) {
			currentSprite->Draw(commandList);
		}

#ifdef USE_IMGUI
		ImGuiManager::Draw();
#endif

		dxCommon->PostDraw();
	}

	// 終了時に一度だけ実行。ImGuiと音声を終了する。
	void Finalize() {
#ifdef USE_IMGUI
		ImGuiManager::Finalize();
#endif
		// XAudio2を先に解放
		Audio::Finalize();

		// 音声データを解放
		Audio::Unload(&soundData);

		// 入力クラスの解放
		delete input;
		input = nullptr;
	}

} // namespace Game

// ============================================================================
// 13. エントリーポイント
// ============================================================================
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	Game::Run();
	return 0;
}

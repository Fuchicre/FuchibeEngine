#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include "WindowsApi.h"
#include "FixedFps.h"
#include <array>
#include <string>
#include <dxcapi.h>
#include <chrono>
#include "externals/DirectXTex/DirectXTex.h"

class DirectXPlatform {
public:
	// 初期化関数
	void Initialize(WindowsApi* windowsApi);

	// SRVの指定番号のCPUデスクリプタハンドルを取得する関数
	D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCPUDescriptorHandle(uint32_t index);

	// SRVの指定番号のGPUデスクリプタハンドルを取得する関数
	D3D12_GPU_DESCRIPTOR_HANDLE GetSRVGPUDescriptorHandle(uint32_t index);

	ID3D12Device* GetDevice() const { return mDevice.Get(); }
	ID3D12GraphicsCommandList* GetCommandList() const { return mCommandList.Get(); }

	// CompileShader関数
	Microsoft::WRL::ComPtr<IDxcBlob> CompileShader(
		const std::wstring& filePath,
		const wchar_t* profile);

	// リソース生成関数
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(size_t sizeInBytes);

	// テクスチャリソースの生成関数
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateTextureResource(
		const DirectX::TexMetadata& metaData);

	// リソース転送関数
	[[nodiscard]] Microsoft::WRL::ComPtr<ID3D12Resource> UploadTextureData(
		const Microsoft::WRL::ComPtr<ID3D12Resource>& texture,
		const DirectX::ScratchImage& mipImages);

	// 描画前処理関数
	void PreDraw();

	// 描画後処理関数
	void PostDraw();

	// コマンドリストのクローズ・実行・GPUフェンス待機・リセットのみを行う関数
	void ExecuteCommandListAndWait();

	// SRVインデックスを自動採番する関数
	uint32_t AllocateSrvIndex();

	// 終了処理関数
	void Finalize();

private:

	// デバイスの生成関数
	void CreateDevice();

	// コマンド関連の初期化関数
	void CommandInitialize();

	// スワップチェーンの生成関数
	void CreateSwapChain();

	// 深度バッファの生成関数
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthBuffer(
		int32_t width,
		int32_t height);

	// 各種デスクリプタヒープ・テクスチャの生成関数
	void CreateDepthStencilTexture();

	// デスクリプタヒープの生成関数
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(
		D3D12_DESCRIPTOR_HEAP_TYPE heapType,
		UINT numDescriptors,
		bool shaderVisible);

	// レンダーターゲットビューの初期化関数
	void RenderTargetViewInitialize();

	// 深度ステンシルビューの初期化関数
	void DepthStencilViewInitialize();

	// フェンスの初期化関数
	void FenceInitialize();

	// ビューポート矩形の初期化関数
	void ViewportRectInitialize();

	// シザリング矩形の初期化関数
	void ScissorRectInitialize();

	// DXCコンパイラの生成関数
	void CreateDxcCompiler();

	// ImGuiの初期化関数
	void ImGuiInitialize();

	// DescriptorCPUHandle取得関数
	static D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(
		const Microsoft::WRL::ComPtr<ID3D12DescriptorHeap>& descriptorHeap,
		uint32_t descriptorSize,
		uint32_t index);

	// DescriptorGPUHandle取得関数
	static D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(
		const Microsoft::WRL::ComPtr<ID3D12DescriptorHeap>& descriptorHeap,
		uint32_t descriptorSize,
		uint32_t index);

	// FPS固定初期化関数
	void InitializeFixFps();

	// FPS固定更新関数
	void UpdateFixFps();

public:
	// 最大SRV数(最大テクスチャ枚数)
	static const uint32_t kMaxSRVCount;

private:
	// WindowsAPI
	WindowsApi* mWindowsApi = nullptr;

	// DirectX12デバイス
	Microsoft::WRL::ComPtr<ID3D12Device> mDevice;

	// DXGIファクトリ
	Microsoft::WRL::ComPtr<IDXGIFactory7> mDxgiFactory;

	// コマンドキュー
	Microsoft::WRL::ComPtr<ID3D12CommandQueue> mCommandQueue;

	// コマンドアロケータ
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> mCommandAllocator;

	// コマンドリスト
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> mCommandList;

	uint32_t mDescriptorSizeRTV = 0;
	uint32_t mDescriptorSizeSRV = 0;
	uint32_t mDescriptorSizeDSV = 0;

	// スワップチェーン
	Microsoft::WRL::ComPtr<IDXGISwapChain4> mSwapChain;
	std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, 2> mSwapChainResources;

	// 各種デスクリプタヒープ
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> mRtvDescriptorHeap;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> mSrvDescriptorHeap;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> mDsvDescriptorHeap;

	// 次に割り当てるSRVインデックス(0番はImGuiで使用するため1番から開始する)
	uint32_t mNextSrvIndex = 1;

	// DepthStencilResource
	Microsoft::WRL::ComPtr<ID3D12Resource> mDepthStencilResource;

	// フェンス
	Microsoft::WRL::ComPtr<ID3D12Fence> mFence;
	uint64_t mFenceValue = 0;
	HANDLE mFenceEvent = nullptr;

	// ビューポートとシザー矩形
	D3D12_VIEWPORT mViewport{};
	D3D12_RECT mScissorRect{};

	// DXC関連
	Microsoft::WRL::ComPtr<IDxcUtils> mDxcUtils;
	Microsoft::WRL::ComPtr<IDxcCompiler3> mDxcCompiler;
	Microsoft::WRL::ComPtr<IDxcIncludeHandler> mDxcIncludeHandler;

	static constexpr UINT kBufferCount = 2;
	static constexpr DXGI_FORMAT kRtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;

	// FPS固定処理
	FixedFps mFixedFps;
};
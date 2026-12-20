#pragma once
#include "DirectXPlatform.h"

class SrvManager {
public:

	// 初期化関数
	void Initialize(DirectXPlatform* dxPlatform);

	// シングルトンインスタンスの取得関数
	static SrvManager* GetInstance();

	// 終了処理関数
	void Finalize();

	// 確保関数
	uint32_t Allocate();

	// SRVの指定番号のCPUデスクリプタハンドルを取得する関数
	D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCPUDescriptorHandle(uint32_t index);

	// SRVの指定番号のGPUデスクリプタハンドルを取得する関数
	D3D12_GPU_DESCRIPTOR_HANDLE GetSRVGPUDescriptorHandle(uint32_t index);

	// SRV用のデスクリプタヒープを取得する関数(描画時のヒープ設定やImGui用)
	ID3D12DescriptorHeap* GetDescriptorHeap() const { return mDescriptorHeap.Get(); }

	// SRV生成関数(テクスチャ用)
	void CreateSRVForTexture(uint32_t srvIndex, ID3D12Resource* resource, DXGI_FORMAT format, UINT mipLevels);

	// SRV生成関数(Structured Buffer用)
	void CreateSRVForStructuredBuffer(uint32_t srvIndex, ID3D12Resource* resource, UINT numElements, UINT structureByteStride);

	// 描画前処理(SRVヒープをセットする)
	void PreDraw();

	// SRVセットコマンド関数
	void SetGraphicsRootDescriptorTable(UINT rootParameterIndex, uint32_t srvIndex);

	// SRV確保可能チェック関数
	bool UpperLimitCheck() const;

	// 最大SRV数(最大テクスチャ枚数)
	static const uint32_t kMaxSRVCount;

private:

	// シングルトンインスタンス
	static SrvManager* instance;

	// 外部からのnewやコピーを防ぐ
	SrvManager() = default;
	~SrvManager() = default;
	SrvManager(const SrvManager&) = delete;
	SrvManager& operator=(const SrvManager&) = delete;

	DirectXPlatform* mDxPlatform = nullptr;

	// SRV用のデスクリプタサイズ
	uint32_t mDescriptorSize = 0;

	// SRV用のデスクリプタヒープ
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> mDescriptorHeap;

	// 次に割り当てるSRVインデックス(0番は予約して1番から開始する。現状ImGui側もAllocateで1番以降を確保するため0番は未使用)
	uint32_t mNextSrvIndex = 1;
};
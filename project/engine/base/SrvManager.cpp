#include "SrvManager.h"
#include <cassert>

const uint32_t SrvManager::kMaxSRVCount = 512;
SrvManager* SrvManager::instance = nullptr;

// 初期化関数
void SrvManager::Initialize(DirectXPlatform* dxPlatform) {

	// 引数で受け取ってメンバ変数に記録する
	this->mDxPlatform = dxPlatform;

	// SRV用デスクリプタヒープの生成
	mDescriptorHeap = mDxPlatform->CreateDescriptorHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, kMaxSRVCount, true);

	// デスクリプタ1個分のサイズを取得して記録する
	mDescriptorSize = mDxPlatform->GetDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
}

// シングルトンインスタンスの取得関数
SrvManager* SrvManager::GetInstance() {
	if (instance == nullptr) {
		instance = new SrvManager();
	}
	return instance;
}

// 終了処理関数
void SrvManager::Finalize() {
	if (instance) {
		delete instance;
		instance = nullptr;
	}
}

// 確保関数
uint32_t SrvManager::Allocate() {

	// 上限に達していないかチェックしてassert
	assert(mNextSrvIndex < kMaxSRVCount);

	// return する番号を一旦記録しておく
	uint32_t index = mNextSrvIndex;

	// 次回のために番号を1進める
	mNextSrvIndex++;

	// 上で記録した番号をreturn
	return index;
}

// SRVの指定番号のCPUデスクリプタハンドルを取得する関数
D3D12_CPU_DESCRIPTOR_HANDLE SrvManager::GetSRVCPUDescriptorHandle(uint32_t index) {
	D3D12_CPU_DESCRIPTOR_HANDLE handleCPU = mDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
	handleCPU.ptr += (static_cast<SIZE_T>(mDescriptorSize) * index);
	return handleCPU;
}

// SRVの指定番号のGPUデスクリプタハンドルを取得する関数
D3D12_GPU_DESCRIPTOR_HANDLE SrvManager::GetSRVGPUDescriptorHandle(uint32_t index) {
	D3D12_GPU_DESCRIPTOR_HANDLE handleGPU = mDescriptorHeap->GetGPUDescriptorHandleForHeapStart();
	handleGPU.ptr += (static_cast<UINT64>(mDescriptorSize) * index);
	return handleGPU;
}

// SRV生成関数(テクスチャ用)
void SrvManager::CreateSRVForTexture(uint32_t srvIndex, ID3D12Resource* resource, DXGI_FORMAT format, UINT mipLevels) {

	assert(resource);

	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};

	// srvDescの各項目を埋める
	srvDesc.Format = format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D; // 2Dテクスチャ
	srvDesc.Texture2D.MipLevels = mipLevels;

	mDxPlatform->GetDevice()->CreateShaderResourceView(resource, &srvDesc, GetSRVCPUDescriptorHandle(srvIndex));
}

// SRV生成関数(Structured Buffer用)
void SrvManager::CreateSRVForStructuredBuffer(uint32_t srvIndex, ID3D12Resource* resource, UINT numElements, UINT structureByteStride) {

	assert(resource);

	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};

	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
	srvDesc.Buffer.FirstElement = 0;
	srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
	srvDesc.Buffer.NumElements = numElements;
	srvDesc.Buffer.StructureByteStride = structureByteStride;

	mDxPlatform->GetDevice()->CreateShaderResourceView(resource, &srvDesc, GetSRVCPUDescriptorHandle(srvIndex));
}

// 描画前処理関数(1フレームに1度だけ呼び出す)
void SrvManager::PreDraw() {

	// 描画用のDescriptorHeapの設定
	ID3D12DescriptorHeap* descriptorHeaps[] = { mDescriptorHeap.Get() };
	mDxPlatform->GetCommandList()->SetDescriptorHeaps(1, descriptorHeaps);
}

// SRVセットコマンド
void SrvManager::SetGraphicsRootDescriptorTable(UINT rootParameterIndex, uint32_t srvIndex) {
	mDxPlatform->GetCommandList()->SetGraphicsRootDescriptorTable(rootParameterIndex, GetSRVGPUDescriptorHandle(srvIndex));
}

// SRV確保可能チェック関数
bool SrvManager::UpperLimitCheck() const {
	// 上限に達していなければtrue、そうでなければfalseを返す
	return mNextSrvIndex < kMaxSRVCount;
}
#include "TextureManager.h"
#include "StringUtility.h"
#include <cassert>

// シングルトンインスタンスの初期化
TextureManager* TextureManager::instance = nullptr;

// シングルトンインスタンスの取得関数
TextureManager* TextureManager::GetInstance() {
	if (instance == nullptr) {
		instance = new TextureManager();
	}
	return instance;
}

// 初期化関数
void TextureManager::Initialize(DirectXPlatform* dxPlatform, SrvManager* srvManager) {

	assert(dxPlatform);
	assert(srvManager);

	// 引数で受け取ってメンバ変数に記録する
	mDxPlatform = dxPlatform;
	mSrvManager = srvManager;

	// SRVの数と同数
	mTextureDatas.reserve(SrvManager::kMaxSRVCount);
}

// テクスチャファイル読み込み関数
void TextureManager::LoadTexture(const std::string& filePath) {

	// 読み込み済みのテクスチャを検索する
	if (mTextureDatas.contains(filePath)) {
		// 読み込み済みの場合は早期リターンする
		return;
	}

	// テクスチャ枚数上限チェック
	assert(mSrvManager->UpperLimitCheck());

	// テクスチャファイルを読んで、プログラムで扱えるようにする
	DirectX::ScratchImage image{};
	std::wstring filePathW = StringUtility::ConvertString(filePath);
	HRESULT hr = DirectX::LoadFromWICFile(filePathW.c_str(), DirectX::WIC_FLAGS_FORCE_SRGB, nullptr, image);
	assert(SUCCEEDED(hr));

	// ミップマップの作成
	DirectX::ScratchImage mipImages{};
	hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_SRGB, 0, mipImages);
	assert(SUCCEEDED(hr));

	// テクスチャデータを追加
	// 追加したテクスチャデータの参照を取得する
	TextureData& textureData = mTextureDatas[filePath];

	// テクスチャデータの書き込み
	textureData.metadata = mipImages.GetMetadata();
	textureData.resource = mDxPlatform->CreateTextureResource(textureData.metadata);

	// SrvManagerからSRVインデックスを確保し、ハンドルを取得する
	textureData.srvIndex = mSrvManager->Allocate();
	textureData.srvHandleCPU = mSrvManager->GetSRVCPUDescriptorHandle(textureData.srvIndex);
	textureData.srvHandleGPU = mSrvManager->GetSRVGPUDescriptorHandle(textureData.srvIndex);

	// SRVの作成
	mSrvManager->CreateSRVForTexture(
		textureData.srvIndex,
		textureData.resource.Get(),
		textureData.metadata.format,
		static_cast<UINT>(textureData.metadata.mipLevels));

	// テクスチャデータの転送(戻り値の中間リソースを受け取り、GPU完了待ちを行う)
	Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource = mDxPlatform->UploadTextureData(textureData.resource, mipImages);
	mDxPlatform->ExecuteCommandListAndWait();
}

// ファイルパスからSRVインデックスを取得する関数
uint32_t TextureManager::GetSrvIndex(const std::string& filePath) {

	// 読み込み済みテクスチャデータを検索する
	assert(mTextureDatas.contains(filePath));

	TextureData& textureData = mTextureDatas.at(filePath);
	return textureData.srvIndex;
}

// ファイルパスからGPUハンドルを取得する関数
D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSrvHandleGPU(const std::string& filePath) {

	// 読み込み済みテクスチャデータを検索する
	assert(mTextureDatas.contains(filePath));

	TextureData& textureData = mTextureDatas.at(filePath);
	return textureData.srvHandleGPU;
}

// メタデータを取得する関数
const DirectX::TexMetadata& TextureManager::GetMetadata(const std::string& filePath) {

	// 読み込み済みテクスチャデータを検索する
	assert(mTextureDatas.contains(filePath));

	// テクスチャデータを取得する
	TextureData& textureData = mTextureDatas.at(filePath);
	return textureData.metadata;
}

// 終了関数
void TextureManager::Finalize() {
	if (instance) {
		delete instance;
		instance = nullptr;
	}
}
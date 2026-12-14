#include "TextureManager.h"
#include "StringUtility.h"
#include <algorithm>
#include <cassert>

// シングルトンインスタンスの初期化
TextureManager* TextureManager::instance = nullptr;

// ImGuiで0番を使用するため、1番から使用するようにする
uint32_t TextureManager::kSRVIndexTop = 1;

// シングルトンインスタンスの取得関数
TextureManager* TextureManager::GetInstance() {
	if (instance == nullptr) {
		instance = new TextureManager();
	}
	return instance;
}

// 初期化関数
void TextureManager::Initialize(DirectXPlatform* dxPlatform) {

	// 引数で受け取ってメンバ変数に記録する
	mDxPlatform = dxPlatform;

	// SRVの数と同数
	mTextureDatas.reserve(DirectXPlatform::kMaxSRVCount);
}

// テクスチャファイル読み込み関数
void TextureManager::LoadTexture(const std::string& filePath) {

	// 読み込み済みのテクスチャを検索する
	auto it = std::find_if(mTextureDatas.begin(), mTextureDatas.end(),
		[&](TextureData& textureData) {
			return textureData.filePath == filePath;
		});

	// 読み込み済みの場合は早期リターンする
	if (it != mTextureDatas.end()) {
		return;
	}

	// テクスチャ枚数上限チェック
	assert(mTextureDatas.size() + kSRVIndexTop < DirectXPlatform::kMaxSRVCount);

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
	mTextureDatas.resize(mTextureDatas.size() + 1);

	// 追加したテクスチャデータの参照を取得する
	TextureData& textureData = mTextureDatas.back();

	// テクスチャデータの書き込み
	textureData.filePath = filePath;
	textureData.metadata = mipImages.GetMetadata();
	textureData.resource = mDxPlatform->CreateTextureResource(textureData.metadata);

	// テクスチャデータの要素数番号からSRVのインデックスを計算する
	uint32_t srvIndex = mDxPlatform->AllocateSrvIndex();
	textureData.srvIndex = srvIndex;
	textureData.srvHandleCPU = mDxPlatform->GetSRVCPUDescriptorHandle(srvIndex);
	textureData.srvHandleGPU = mDxPlatform->GetSRVGPUDescriptorHandle(srvIndex);

	// SRVの作成
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.Format = textureData.metadata.format;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = static_cast<UINT>(textureData.metadata.mipLevels);
	mDxPlatform->GetDevice()->CreateShaderResourceView(textureData.resource.Get(), &srvDesc, textureData.srvHandleCPU);

	// テクスチャデータの転送(戻り値の中間リソースを受け取り、GPU完了待ちを行う)
	Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource = mDxPlatform->UploadTextureData(textureData.resource, mipImages);
	mDxPlatform->ExecuteCommandListAndWait();
}

// ファイルパスからテクスチャ番号を取得する関数
uint32_t TextureManager::GetTextureIndexByFilePath(const std::string& filePath) {

	// 読み込み済みテクスチャデータを検索する
	auto it = std::find_if(mTextureDatas.begin(), mTextureDatas.end(),
		[&](TextureData& textureData) {
			return textureData.filePath == filePath;
		});

	if (it != mTextureDatas.end()) {
		// 読み込み済みなら要素番号を返す
		uint32_t textureIndex = static_cast<uint32_t>(std::distance(mTextureDatas.begin(), it));
		return textureIndex;
	}

	assert(0);
	return 0;
}

// テクスチャ番号からGPUハンドルを取得する関数
D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSrvHandleGPU(uint32_t textureIndex) {

	// 範囲外指定違反のチェック
	assert(textureIndex < mTextureDatas.size());

	TextureData& textureData = mTextureDatas[textureIndex];
	return textureData.srvHandleGPU;
}

// メタデータを取得する関数
const DirectX::TexMetadata& TextureManager::GetMetadata(uint32_t textureIndex) {

	// 範囲外指定違反のチェック
	assert(textureIndex < mTextureDatas.size());

	// テクスチャデータを取得する
	TextureData& textureData = mTextureDatas[textureIndex];
	return textureData.metadata;
}

// 終了関数
void TextureManager::Finalize() {
	if (instance) {
		delete instance;
		instance = nullptr;
	}
}
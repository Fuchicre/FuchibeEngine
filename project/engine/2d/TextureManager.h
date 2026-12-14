#pragma once
#include <string>
#include "DirectXPlatform.h"

class TextureManager {

public:

	// シングルトンインスタンスの取得関数
	static TextureManager* GetInstance();

	// 初期化関数
	void Initialize(DirectXPlatform* directXPlatform);

	// テクスチャファイル読み込み関数
	void LoadTexture(const std::string& filePath);

	// SRVインデックスの開始番号を取得する関数
	uint32_t GetTextureIndexByFilePath(const std::string& filePath);

	// テクスチャ番号からGPUハンドルを取得する関数
	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(uint32_t textureIndex);

	// メタデータを取得する関数
	const DirectX::TexMetadata& GetMetadata(uint32_t textureIndex);

	// 終了関数
	void Finalize();

private:

	// シングルトンインスタンス
	static TextureManager* instance;

	// コンストラクタの隠蔽
	TextureManager() = default;

	// デストラクタの隠蔽
	~TextureManager() = default;

	// コピーコンストラクタの封印
	TextureManager(TextureManager&) = delete;

	// コピー代入演算子の封印
	TextureManager& operator=(TextureManager&) = delete;

	// テクスチャ1枚分のデータ
	struct TextureData {
		// ファイルパス
		std::string filePath;
		// メタデータ
		DirectX::TexMetadata metadata;
		// テクスチャリソース
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		// SRVインデックス
		uint32_t srvIndex = 0;
		// SRVのCPUハンドル
		D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU{};
		// SRVのGPUハンドル
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU{};
	};

	// テクスチャデータ
	std::vector<TextureData> mTextureDatas;

	// DirextXPlatform のポインタ
	DirectXPlatform* mDxPlatform = nullptr;

	// SRVインデックスの開始番号
	static uint32_t kSRVIndexTop;
};
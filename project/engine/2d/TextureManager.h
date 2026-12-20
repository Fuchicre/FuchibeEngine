#pragma once
#include <string>
#include <unordered_map>
#include "DirectXPlatform.h"
#include "SrvManager.h"

class TextureManager {

public:

	// シングルトンインスタンスの取得関数
	static TextureManager* GetInstance();

	// 初期化関数
	void Initialize(DirectXPlatform* directXPlatform, SrvManager* srvManager);

	// テクスチャファイル読み込み関数
	void LoadTexture(const std::string& filePath);

	// ファイルパスからSRVインデックスを取得する関数
	uint32_t GetSrvIndex(const std::string& filePath);

	// ファイルパスからGPUハンドルを取得する関数
	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(const std::string& filePath);

	// メタデータを取得する関数
	const DirectX::TexMetadata& GetMetadata(const std::string& filePath);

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
		// メタデータ
		DirectX::TexMetadata metadata{};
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
	std::unordered_map<std::string, TextureData> mTextureDatas;

	// DirectXPlatform のポインタ
	DirectXPlatform* mDxPlatform = nullptr;

	// SrvManager のポインタ
	SrvManager* mSrvManager = nullptr;
};
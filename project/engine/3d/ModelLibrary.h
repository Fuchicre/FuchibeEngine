#pragma once
#include <map>
#include <string>
#include <memory>
#include "ModelInstance.h"
#include "ModelManager.h"

// 前方宣言
class SrvManager;

class ModelLibrary {

public:

	// 初期化関数
	void Initialize(DirectXPlatform* dxPlatform, SrvManager* srvManager);

	// シングルトンインスタンスの取得関数
	static ModelLibrary* GetInstance();

	// objファイル読み込み関数
	void LoadModel(const std::string& filePath);

	// モデルデータ取得関数
	ModelInstance* FindModel(const std::string& filePath);

	// 終了関数
	void Finalize();

private:

	// シングルトンインスタンス
	static ModelLibrary* instance;

	// コンストラクタの隠蔽
	ModelLibrary() = default;

	// デストラクタの隠蔽
	~ModelLibrary() = default;

	// コピーコンストラクタの封印
	ModelLibrary(ModelLibrary&) = delete;

	// コピー代入演算子の封印
	ModelLibrary& operator=(ModelLibrary&) = delete;

	// モデルデータ
	std::map<std::string, std::unique_ptr<ModelInstance>> mModels;

	// DirectXPlatformのポインタ
	DirectXPlatform* mDxPlatform = nullptr;

	// SrvManagerのポインタ
	SrvManager* mSrvManager = nullptr;

	ModelManager* mModelManager = nullptr;
};
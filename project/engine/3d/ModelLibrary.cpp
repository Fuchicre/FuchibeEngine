#include "ModelLibrary.h"
#include <filesystem>

ModelLibrary* ModelLibrary::instance = nullptr;

// 初期化関数
void ModelLibrary::Initialize(DirectXPlatform* dxPlatform) {

	// 引数で受け取ってメンバ変数に記録する
	mDxPlatform = dxPlatform;

	mModelManager = new ModelManager();
	mModelManager->Initilize(mDxPlatform);
}

// シングルトンインスタンスの取得関数
ModelLibrary* ModelLibrary::GetInstance() {
	if (instance == nullptr) {
		instance = new ModelLibrary();
	}
	return instance;
}

// objファイル読み込み関数
void ModelLibrary::LoadModel(const std::string& filePath) {

	// 読み込むモデルを検索する
	if (mModels.contains(filePath)) {
		// 読み込み済みなら早期リターンする
		return;
	}

	// ファイルパスからディレクトリ部分とファイル名部分を分離する
	std::filesystem::path path(filePath);
	std::string directoryPath = path.has_parent_path() ? path.parent_path().generic_string() : "";
	std::string filename = path.filename().string();

	// 先頭に "resources" が付いていない場合だけ補完する
	if (directoryPath.empty()) {
		directoryPath = "resources";
	} else if (!directoryPath.starts_with("resources")) {
		directoryPath = "resources/" + directoryPath;
	}

	// モデルの生成とファイル読み込みと初期化(第3引数は必ずfilenameにする)
	std::unique_ptr<ModelInstance> model = std::make_unique<ModelInstance>();
	model->Initilize(mModelManager, directoryPath, filename);

	// モデルをmapコンテナに格納する
	mModels.insert(std::make_pair(filePath, std::move(model)));
}

// モデルデータ取得関数
ModelInstance* ModelLibrary::FindModel(const std::string& filePath) {

	// 読み込み済みモデルを検索する
	if (mModels.contains(filePath)) {
		// 読み込み済みモデルを戻り値としてreturnする
		return mModels.at(filePath).get();
	}
	// ファイル名一致なし
	return nullptr;
}

// 終了関数
void ModelLibrary::Finalize() {
	if (instance) {
		delete instance->mModelManager;
		instance->mModelManager = nullptr;
		delete instance;
		instance = nullptr;
	}
}
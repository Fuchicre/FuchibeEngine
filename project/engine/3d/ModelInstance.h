#pragma once
#include <cstdint>
#include <string>
#include "ModelManager.h"
#include "Material.h"
#include "ModelData.h"

class ModelInstance {

public:

	// 初期化関数
	void Initialize(ModelManager* modelManager, const std::string& directoryPath, const std::string& filename);

	// 描画関数
	void Draw(const std::string& overrideTextureFilePath = "");

	// mtlファイルを読み取る関数
	static MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);

	// objファイルを読み取る関数
	static ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);

	// 頂点データ作成関数
	void CreateVertexData();

	// マテリアルデータ作成関数
	void CreateMaterialData();

	// マテリアルデータのゲッター
	Material* GetMaterialData() { return mMaterialData; }

private:

	// ModelManagerのポインタ
	ModelManager* mModelManager = nullptr;

	// objファイルのデータ
	ModelData mModelData;

	// バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> mVertexResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> mMaterialResource;

	// バッファリソース内のデータを指すポインタ
	VertexData* mVertexData = nullptr;
	Material* mMaterialData = nullptr;

	// バッファリソースの使い道を補足するバッファビュー
	D3D12_VERTEX_BUFFER_VIEW mVertexBufferView{};
};
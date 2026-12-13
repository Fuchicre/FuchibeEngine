#include "ModelInstance.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include "TextureManager.h"
#include "MeshManager.h"

// 初期化関数
void ModelInstance::Initialize(ModelManager* modelManager, const std::string& directoryPath, const std::string& filename) {

	// 引数で受け取ってメンバ変数に記録する
	mModelManager = modelManager;

	// モデル読み込み
	mModelData = LoadObjFile(directoryPath, filename);

	// 頂点データ作成
	CreateVertexData();

	// マテリアルデータ作成
	CreateMaterialData();

	// objが参照しているテクスチャファイルの読み込み
	TextureManager::GetInstance()->LoadTexture(mModelData.material.textureFilePath);

	// 読み込んだテクスチャの番号を取得する
	mModelData.material.textureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(mModelData.material.textureFilePath);
}

// 描画関数
void ModelInstance::Draw(uint32_t overrideTextureIndex) {

	DirectXPlatform* dxPlatform = mModelManager->GetDxPlatform();

	// コマンドリストの取得
	ID3D12GraphicsCommandList* commandList = dxPlatform->GetCommandList();

	// 使用するテクスチャインデックスを決定する
	uint32_t textureIndex = (overrideTextureIndex != UINT32_MAX) ? overrideTextureIndex : mModelData.material.textureIndex;

	// 頂点バッファビュー(VBV)を設定
	commandList->IASetVertexBuffers(0, 1, &mVertexBufferView);

	// マテリアル用のCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(0, mMaterialResource->GetGPUVirtualAddress());

	// SRVのDescriptorTableの先頭を設定(テクスチャ)
	commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(textureIndex));

	// 描画!(DrawCall/ドローコール)
	commandList->DrawInstanced(UINT(mModelData.vertices.size()), 1, 0, 0);
}

// mtlファイルを読み取る関数
MaterialData ModelInstance::LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename) {

	// ①必要な変数の宣言 //

	// 構築するMaterialData
	MaterialData materialData;

	// ファイルから読んだ1行を格納するもの
	std::string line;

	// ②ファイルを開く //
	std::ifstream file(directoryPath + "/" + filename);

	// とりあえず開けなかったら止める
	assert(file.is_open());

	// ③実際にファイルを読み、MaterialDataを構築していく //

	while (std::getline(file, line)) {
		std::string identifier;
		std::istringstream s(line);
		s >> identifier;

		// identifierに応じた処理
		if (identifier == "map_Kd") {
			std::string textureFilename;
			s >> textureFilename;

			// 連結してファイルパスにする
			materialData.textureFilePath = directoryPath + "/" + textureFilename;
		}
	}

	// ④MaterialDataを返す
	return materialData;
}

// objファイルを読み取る関数
ModelData ModelInstance::LoadObjFile(const std::string& directoryPath, const std::string& filename) {

	// ①中で必要となる変数の宣言 //

	// 構築するModelData
	ModelData modelData;

	// 位置
	std::vector<Vector4> positions;

	// 法線
	std::vector<Vector3> normals;

	// テクスチャ座標
	std::vector<Vector2> texcoords;

	// ファイルから読み込んだ1行を格納するもの
	std::string line;

	// ②ファイルを開く //
	std::ifstream file(directoryPath + "/" + filename);

	// とりあえず開けなかったら止める
	assert(file.is_open());

	// ③実際にファイルを読み、ModelDataを構築していく //
	while (std::getline(file, line)) {

		std::string identifier;
		std::istringstream s(line);

		// 先頭の識別子を読む
		s >> identifier;

		// identifierに応じた処理
		if (identifier == "v") {
			Vector4 position;
			s >> position.x >> position.y >> position.z;
			position.w = 1.0f;

			// 位置のX座標を反転させる
			position.x *= -1.0f;
			positions.push_back(position);
		} else if (identifier == "vt") {
			Vector2 texcoord;
			s >> texcoord.x >> texcoord.y;

			// すべてのモデルのUVのY(V軸)を読み込み時点で反転させ、DirectXの左上原点に統一する
			texcoord.y = 1.0f - texcoord.y;
			texcoords.push_back(texcoord);
		} else if (identifier == "vn") {
			Vector3 normal;
			s >> normal.x >> normal.y >> normal.z;

			// 法線のX座標を反転させる
			normal.x *= -1.0f;
			normals.push_back(normal);
		} else if (identifier == "f") {

			VertexData triangle[3];

			// 面は三角形限定(その他は未対応)
			for (int32_t faceVertex = 0; faceVertex < 3; ++faceVertex) {
				std::string vertexDefinition;
				s >> vertexDefinition;

				// 頂点の要素へのIndexは「位置/UV/法線」で格納されているため、分解してIndexを取得する
				std::istringstream v(vertexDefinition);
				uint32_t elementIndices[3];

				for (int32_t element = 0; element < 3; ++element) {
					std::string index;

					// 「/区切り」でIndexを読んでいく
					std::getline(v, index, '/');
					elementIndices[element] = std::stoi(index);
				}

				// 要素のIndexから実際の要素の値を取得して、頂点を構築する
				Vector4 position = positions[elementIndices[0] - 1];
				Vector2 texcoord = texcoords[elementIndices[1] - 1];
				Vector3 normal = normals[elementIndices[2] - 1];
				triangle[faceVertex] = { position, texcoord, normal };
			}
			// 頂点を逆順で登録することで、回り順を逆にする
			modelData.vertices.push_back(triangle[2]);
			modelData.vertices.push_back(triangle[1]);
			modelData.vertices.push_back(triangle[0]);
		} else if (identifier == "mtllib") {

			// materialTemplateLibraryファイルの名前を取得する
			std::string materialFilename;
			s >> materialFilename;

			// 基本的にobjファイルと同一階層にmtlを存在させるため、ディレクトリ名とファイル名を渡す
			modelData.material = LoadMaterialTemplateFile(directoryPath, materialFilename);
		}
	}
	// ④modelDataを返す //
	return modelData;
}

// 頂点データ作成関数
void ModelInstance::CreateVertexData() {

	DirectXPlatform* dxPlatform = mModelManager->GetDxPlatform();

	// 頂点バッファのサイズをモデルの頂点数に合わせる
	UINT sizeInBytes = static_cast<UINT>(sizeof(VertexData) * mModelData.vertices.size());

	// VertexResourceを作る
	mVertexResource = dxPlatform->CreateBufferResource(sizeInBytes);

	// VertexBufferViewを作成する(値を設定するだけ)
	// リソースの先頭アドレスから使う
	mVertexBufferView.BufferLocation = mVertexResource->GetGPUVirtualAddress();

	// 使用するリソースのサイズは頂点4つ分
	mVertexBufferView.SizeInBytes = sizeInBytes;

	// 1頂点あたりのサイズ
	mVertexBufferView.StrideInBytes = sizeof(VertexData);

	// VertexResourceにデータを書き込むためのアドレスを取得してvertexDataに割り当てる
	mVertexResource->Map(0, nullptr, reinterpret_cast<void**>(&mVertexData));
	std::memcpy(mVertexData, mModelData.vertices.data(), sizeInBytes);
}

// マテリアルデータ作成関数
void ModelInstance::CreateMaterialData() {

	DirectXPlatform* dxPlatform = mModelManager->GetDxPlatform();

	// マテリアル用のリソースを作る。今回はcolor1つ分のサイズを用意する
	mMaterialResource = dxPlatform->CreateBufferResource(sizeof(Material));

	// マテリアルにデータを書き込む
	mMaterialData = nullptr;

	// 書き込むためのアドレスを取得する
	mMaterialResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&mMaterialData));

	// 構造体の各メンバにデータを代入する

	// 白色にする
	mMaterialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);

	// Lightingを有効にする
	mMaterialData->enableLighting = true;
	mMaterialData->uvTransform = MathUtils::MakeIdentity4x4();
	mMaterialData->shininess = 30.0f;
	mMaterialData->specularType = 0;
}
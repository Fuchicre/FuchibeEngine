#include "MeshInstance.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <cassert>
#include "DirectXPlatform.h"
#include "MeshManager.h"
#include "TextureManager.h"
#include "WindowsApi.h"
#include <numbers>

// 初期化関数
void MeshInstance::Initilize(MeshManager* meshManager, uint32_t srvIndex) {

	// 引数で受け取ってメンバ変数に記録する
	this->mMeshManager = meshManager;
	this->mSrvIndex = srvIndex;

	// モデル読み込み
	modelData = LoadObjFile("resources/plane", "plane.obj");

	// 頂点データ作成
	CreateVertexData();

	// マテリアルデータ作成
	CreateMaterialData();

	// 座標変換リソース作成
	CreateTransformationMatrixData();

	// 平行光源リソース作成
	CreateDirectionalLightData();

	// カメラリソース作成
	CreateCameraData();

	// objが参照しているテクスチャファイルの読み込み
	TextureManager::GetInstance()->LoadTexture(modelData.material.textureFilePath);

	// 読み込んだテクスチャの番号を取得する
	modelData.material.textureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(modelData.material.textureFilePath);

	// Transform変数を作成する
	transform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
	cameraTransform = { { 1.0f, 1.0f, 1.0f },
	{ std::numbers::pi_v<float> / 3.0f, std::numbers::pi_v<float>, 0.0f },
	{ 0.0f, 23.0f, 10.0f } };
}

// 更新関数
void MeshInstance::Update() {

	// カメラ行列とビュー行列・射影行列の計算
	Matrix4x4 cameraMatrix = MathUtils::MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
	Matrix4x4 viewMatrix = MathUtils::Inverse(cameraMatrix);
	Matrix4x4 projectionMatrix = MathUtils::MakePerspectiveFovMatrix(0.45f, static_cast<float>(WindowsApi::kClientWidth) / static_cast<float>(WindowsApi::kClientHeight), 0.1f, 100.0f);

	// ViewProjectionMatrixの計算
	Matrix4x4 viewProjectionMatrix = MathUtils::Multiply(viewMatrix, projectionMatrix);

	// カメラのワールド座標を定数バッファに書き込む
	cameraData->worldPosition = { cameraMatrix.m[3][0], cameraMatrix.m[3][1], cameraMatrix.m[3][2] };

	// ワールド行列の計算
	Matrix4x4 worldMatrix = MathUtils::MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);

	// 変換行列・色データを定数バッファ(StructuredBuffer)に書き込む
	transformationMatrixData->wvp = MathUtils::Multiply(worldMatrix, viewProjectionMatrix);
	transformationMatrixData->world = worldMatrix;
	transformationMatrixData->worldInverseTranspose = MathUtils::Transpose(MathUtils::Inverse(worldMatrix));
	transformationMatrixData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
}

// 描画関数
void MeshInstance::Draw() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();

	// コマンドリストの取得
	ID3D12GraphicsCommandList* commandList = dxPlatform->GetCommandList();

	// 頂点バッファビュー(VBV)を設定
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

	// マテリアル用のCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(0, materialResource->GetGPUVirtualAddress());

	// instancing用のDataを読むためにStructuredBufferのSRVを設定する
	commandList->SetGraphicsRootDescriptorTable(1, srvHandleGPU);

	// SRVのDescriptorTableの先頭を設定(テクスチャ)
	commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(modelData.material.textureIndex));

	// DirectionalLight用のCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(3, directionalLightResource->GetGPUVirtualAddress());

	// Camera用のCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(4, cameraResource->GetGPUVirtualAddress());

	// 描画!(DrawCall/ドローコール)
	commandList->DrawInstanced(UINT(modelData.vertices.size()), 1, 0, 0);
}

// mtlファイルを読み取る関数
MaterialData MeshInstance::LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename) {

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
ModelData MeshInstance::LoadObjFile(const std::string& directoryPath, const std::string& filename) {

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
			for (int32_t faceVertex = 0; faceVertex < 3; faceVertex++) {
				std::string vertexDefinition;
				s >> vertexDefinition;

				// 頂点の要素へのIndexは「位置/UV/法線」で格納されているため、分解してIndexを取得する
				std::istringstream v(vertexDefinition);
				uint32_t elementIndices[3];

				for (int32_t element = 0; element < 3; element++) {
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
void MeshInstance::CreateVertexData() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();

	// 頂点バッファのサイズをモデルの頂点数に合わせる
	UINT sizeInBytes = static_cast<UINT>(sizeof(VertexData) * modelData.vertices.size());

	// VertexResourceを作る
	vertexResource = dxPlatform->CreateBufferResource(sizeInBytes);

	// VertexBufferViewを作成する(値を設定するだけ)
	// リソースの先頭アドレスから使う
	vertexBufferView.BufferLocation = vertexResource->GetGPUVirtualAddress();

	// 使用するリソースのサイズは頂点4つ分
	vertexBufferView.SizeInBytes = sizeInBytes;

	// 1頂点あたりのサイズ
	vertexBufferView.StrideInBytes = sizeof(VertexData);

	// VertexResourceにデータを書き込むためのアドレスを取得してvertexDataに割り当てる
	vertexResource->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));
	std::memcpy(vertexData, modelData.vertices.data(), sizeInBytes);
}

// マテリアルデータ作成関数
void MeshInstance::CreateMaterialData() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();

	// マテリアル用のリソースを作る。今回はcolor1つ分のサイズを用意する
	materialResource = dxPlatform->CreateBufferResource(sizeof(Material));

	// マテリアルにデータを書き込む
	materialData = nullptr;

	// 書き込むためのアドレスを取得する
	materialResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&materialData));

	// 構造体の各メンバにデータを代入する

	// 白色にする
	materialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);

	// Lightingを無効にする
	materialData->enableLighting = false;
	materialData->uvTransform = MathUtils::MakeIdentity4x4();
	materialData->shininess = 30.0f;
	materialData->specularType = 0;

}

// 座標変換リソース作成関数
void MeshInstance::CreateTransformationMatrixData() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();

	// StructuredBuffer用のリソースを作成
	transformationMatrixResource = dxPlatform->CreateBufferResource(sizeof(ModelTransformationMatrix));

	// 書き込むためのアドレスを取得
	transformationMatrixResource->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));

	// 単位行列を書き込んでおく
	transformationMatrixData->wvp = MathUtils::MakeIdentity4x4();
	transformationMatrixData->world = MathUtils::MakeIdentity4x4();
	transformationMatrixData->worldInverseTranspose = MathUtils::MakeIdentity4x4();
	transformationMatrixData->color = { 1.0f, 1.0f, 1.0f, 1.0f };

	// StructuredBuffer用のSRVを作成
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
	srvDesc.Buffer.FirstElement = 0;
	srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
	srvDesc.Buffer.NumElements = 1;
	srvDesc.Buffer.StructureByteStride = sizeof(ModelTransformationMatrix);
	dxPlatform->GetDevice()->CreateShaderResourceView(transformationMatrixResource.Get(), &srvDesc, dxPlatform->GetSRVCPUDescriptorHandle(mSrvIndex));

	// GPUハンドルを保持
	srvHandleGPU = dxPlatform->GetSRVGPUDescriptorHandle(mSrvIndex);
}

// 平行光源リソース作成関数
void MeshInstance::CreateDirectionalLightData() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();

	// DirectionalLight用のResourceを作る
	directionalLightResource = dxPlatform->CreateBufferResource(sizeof(DirectionalLight));

	// 書き込むためのアドレスを取得する
	directionalLightResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData));

	// 構造体の各メンバにデータを代入する
	directionalLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	directionalLightData->direction = { 0.0f, -1.0f, 0.0f };

	// 正規化する
	directionalLightData->direction = MathUtils::Normalize(directionalLightData->direction);
	directionalLightData->intensity = 1.0f;
}

// カメラリソース作成関数
void MeshInstance::CreateCameraData() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();

	// Camera用のResourceを作る
	cameraResource = dxPlatform->CreateBufferResource(sizeof(CameraForGPU));

	// 書き込むためのアドレスを取得する
	cameraResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&cameraData));

	// 初期値を代入する
	cameraData->worldPosition = { 0.0f, 0.0f, 0.0f };
}
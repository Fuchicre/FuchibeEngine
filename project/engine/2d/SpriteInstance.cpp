#include "SpriteInstance.h"
#include "SpriteManager.h"
#include "DirectXPlatform.h"
#include "WindowsApi.h"
#include "TextureManager.h"

// 初期化関数
void SpriteInstance::Initialize(SpriteManager* spriteManager, std::string textureFilePath) {

	// 引数で受け取ってメンバ変数に記録する
	this->mSpriteManager = spriteManager;

	// 頂点データ作成関数
	CreateVertexData();

	// マテリアルデータ作成関数
	CreateMaterialData();

	// 座標変換リソース作成関数
	CreateTransformationMatrixData();

	// 単位行列を書きこんでおく
	textureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(textureFilePath);
}

// 更新関数
void SpriteInstance::Update() {

	// 頂点リソースにデータを書き込む(4点分)

	// 左下
	vertexData[0].position = { 0.0f, 1.0f, 0.0f, 1.0f };
	vertexData[0].texcoord = { 0.0f, 1.0f };
	vertexData[0].normal = { 0.0f, 0.0f, -1.0f };

	// 左上
	vertexData[1].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	vertexData[1].texcoord = { 0.0f, 0.0f };
	vertexData[1].normal = { 0.0f, 0.0f, -1.0f };

	// 右下
	vertexData[2].position = { 1.0f, 1.0f, 0.0f, 1.0f };
	vertexData[2].texcoord = { 1.0f, 1.0f };
	vertexData[2].normal = { 0.0f, 0.0f, -1.0f };

	// 右上
	vertexData[3].position = { 1.0f, 0.0f, 0.0f, 1.0f };
	vertexData[3].texcoord = { 1.0f, 0.0f };
	vertexData[3].normal = { 0.0f, 0.0f, -1.0f };

	// インデックスリソースにデータを書き込む(6個分)
	indexData[0] = 0;
	indexData[1] = 1;
	indexData[2] = 2;
	indexData[3] = 1;
	indexData[4] = 3;
	indexData[5] = 2;

	// メンバ変数の座標をTransformに反映させる
	transform.translate = { this->mPosition.x, this->mPosition.y, 0.0f };
	transform.rotate = { 0.0f, 0.0f, this->mRotation };
	transform.scale = { this->mSize.x, this->mSize.y, 1.0f };

	// TransformからWorldMatrixを作る
	Matrix4x4 worldMatrix = MathUtils::MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);

	// ViewMatrixを作って単位行列を代入
	Matrix4x4 viewMatrix = MathUtils::MakeIdentity4x4();

	// ProjectionMatrixを作って並行投影行列を書き込む
	Matrix4x4 projectionMatrix = MathUtils::MakeOrthographicMatrix(
		0.0f, 0.0f,
		static_cast<float>(WindowsApi::kClientWidth), static_cast<float>(WindowsApi::kClientHeight),
		0.0f, 100.0f);

	transformationMatrixData->wvp = MathUtils::Multiply(worldMatrix, MathUtils::Multiply(viewMatrix, projectionMatrix));
	transformationMatrixData->world = worldMatrix;
}

// 描画関数
void SpriteInstance::Draw() {

	DirectXPlatform* dxPlatform = mSpriteManager->GetDirectXPlatform();
	ID3D12GraphicsCommandList* commandList = dxPlatform->GetCommandList();

	// VertexBufferViewを設定
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

	// IndexBufferViewを設定
	commandList->IASetIndexBuffer(&indexBufferView);

	// マテリアルCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(0, materialResource->GetGPUVirtualAddress());

	// 座標変換行列CBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource->GetGPUVirtualAddress());

	// SRVのDescriptorTableの先頭を設定
	commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(textureIndex));

	// 描画!(DrawCall/ドローコール)
	commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);
}

// テクスチャ変更関数
void SpriteInstance::ChangeTexture(std::string textureFilePath) {
	// ファイルパスからテクスチャ番号を検索し、記録しておく
	textureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(textureFilePath);
}

// 頂点データ作成関数
void SpriteInstance::CreateVertexData() {

	DirectXPlatform* dxPlatform = mSpriteManager->GetDirectXPlatform();

	// VertexResourceを作る(矩形なので頂点4つ)
	vertexResource = dxPlatform->CreateBufferResource(sizeof(VertexData) * 4);

	// IndexResourceを作る(三角形2枚なのでインデックス6つ)
	indexResource = dxPlatform->CreateBufferResource(sizeof(uint32_t) * 6);

	// VertexBufferViewを作成する(値を設定するだけ)
	// リソースの先頭アドレスから使う
	vertexBufferView.BufferLocation = vertexResource->GetGPUVirtualAddress();

	// 使用するリソースのサイズは頂点4つ分
	vertexBufferView.SizeInBytes = sizeof(VertexData) * 4;

	// 1頂点あたりのサイズ
	vertexBufferView.StrideInBytes = sizeof(VertexData);

	// IndexBufferViewを作成する(値を設定するだけ)
	indexBufferView.BufferLocation = indexResource->GetGPUVirtualAddress();
	indexBufferView.SizeInBytes = sizeof(uint32_t) * 6;

	// uint32_tなのでR32_UINT
	indexBufferView.Format = DXGI_FORMAT_R32_UINT;

	// VertexResourceにデータを書き込むためのアドレスを取得してvertexDataに割り当てる
	vertexResource->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));

	// IndexResourceにデータを書き込むためのアドレスを取得してindexDataに割り当てる
	indexResource->Map(0, nullptr, reinterpret_cast<void**>(&indexData));
}

// マテリアルデータ作成関数
void SpriteInstance::CreateMaterialData() {

	DirectXPlatform* dxPlatform = mSpriteManager->GetDirectXPlatform();

	// Sprite用のMaterialResourceを作る
	materialResource = dxPlatform->CreateBufferResource(sizeof(Material));

	// 書き込むためのアドレスを取得する
	materialResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&materialData));

	// マテリアルデータの初期値を書き込む //

	// 白色にする
	materialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);

	// SpriteはLightingしないのでfalseにする
	materialData->enableLighting = false;

	materialData->uvTransform = MathUtils::MakeIdentity4x4();
}

// 座標変換リソース作成関数
void SpriteInstance::CreateTransformationMatrixData() {

	DirectXPlatform* dxPlatform = mSpriteManager->GetDirectXPlatform();

	// Sprite用もWVP用と同様にMatrix4x4 2つ分 のサイズ(128バイト)を用意する
	transformationMatrixResource = dxPlatform->CreateBufferResource(sizeof(TransformationMatrix));

	// 書き込むためのアドレスを取得
	transformationMatrixResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));

	// 1つ目の行列(wvp用)に単位行列を書き込む
	transformationMatrixData->wvp = MathUtils::MakeIdentity4x4();

	// 2つ目の行列(world用)にも単位行列を書き込む
	transformationMatrixData->world = MathUtils::MakeIdentity4x4();
}
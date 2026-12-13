#include "SpriteInstance.h"
#include "SpriteManager.h"
#include "DirectXPlatform.h"
#include "WindowsApi.h"
#include "TextureManager.h"

// 初期化関数
void SpriteInstance::Initialize(SpriteManager* spriteManager, uint32_t textureIndex) {

	// 引数で受け取ってメンバ変数に記録する
	this->mSpriteManager = spriteManager;
	this->mTextureIndex = textureIndex;

	// 頂点データ作成
	CreateVertexData();

	// マテリアルデータ作成
	CreateMaterialData();

	// 座標変換リソース作成
	CreateTransformationMatrixData();

	// テクスチャの幅と高さを取得してSpriteの切り出しサイズに反映させる
	if (this->mTextureIndex != UINT32_MAX) {
		// テクスチャサイズをイメージに合わせる関数
		AdjustTextureSizeToImage();
	}
}

// 更新関数
void SpriteInstance::Update() {

	float left = 0.0f - mAnchorPoint.x;
	float right = 1.0f - mAnchorPoint.x;
	float top = 0.0f - mAnchorPoint.y;
	float bottom = 1.0f - mAnchorPoint.y;

	// 左右反転
	if (mIsFlipX) {
		std::swap(left, right);
	}

	// 上下反転
	if (mIsFlipY) {
		std::swap(top, bottom);
	}

	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetadata(mTextureIndex);

	float texLeft = mTextureLeftTop.x / static_cast<float>(metadata.width);
	float texRight = (mTextureLeftTop.x + mTextureSize.x) / static_cast<float>(metadata.width);
	float texTop = mTextureLeftTop.y / static_cast<float>(metadata.height);
	float texBottom = (mTextureLeftTop.y + mTextureSize.y) / static_cast<float>(metadata.height);

	// 頂点リソースにデータを書き込む(4点分)

	// 左下
	mVertexData[0].position = { left, bottom, 0.0f, 1.0f };
	mVertexData[0].texcoord = { texLeft, texBottom };
	mVertexData[0].normal = { 0.0f, 0.0f, -1.0f };

	// 左上
	mVertexData[1].position = { left, top, 0.0f, 1.0f };
	mVertexData[1].texcoord = { texLeft, texTop };
	mVertexData[1].normal = { 0.0f, 0.0f, -1.0f };

	// 右下
	mVertexData[2].position = { right, bottom, 0.0f, 1.0f };
	mVertexData[2].texcoord = { texRight, texBottom };
	mVertexData[2].normal = { 0.0f, 0.0f, -1.0f };

	// 右上
	mVertexData[3].position = { right, top, 0.0f, 1.0f };
	mVertexData[3].texcoord = { texRight, texTop };
	mVertexData[3].normal = { 0.0f, 0.0f, -1.0f };

	// インデックスリソースにデータを書き込む(6個分)
	mIndexData[0] = 0;
	mIndexData[1] = 1;
	mIndexData[2] = 2;
	mIndexData[3] = 1;
	mIndexData[4] = 3;
	mIndexData[5] = 2;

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

	mTransformationMatrixData->wvp = MathUtils::Multiply(worldMatrix, MathUtils::Multiply(viewMatrix, projectionMatrix));
	mTransformationMatrixData->world = worldMatrix;
}

// 描画関数
void SpriteInstance::Draw() {

	DirectXPlatform* dxPlatform = mSpriteManager->GetDirectXPlatform();
	ID3D12GraphicsCommandList* commandList = dxPlatform->GetCommandList();

	// VertexBufferViewを設定
	commandList->IASetVertexBuffers(0, 1, &mVertexBufferView);

	// IndexBufferViewを設定
	commandList->IASetIndexBuffer(&mIndexBufferView);

	// マテリアルCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(0, mMaterialResource->GetGPUVirtualAddress());

	// 座標変換行列CBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(1, mTransformationMatrixResource->GetGPUVirtualAddress());

	// SRVのDescriptorTableの先頭を設定
	commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(mTextureIndex));

	// 描画!(DrawCall/ドローコール)
	commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);
}

// テクスチャ変更関数
void SpriteInstance::ChangeTexture(std::string textureFilePath) {

	// ファイルパスからテクスチャ番号を検索し、記録しておく
	mTextureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(textureFilePath);

	// テクスチャサイズをイメージに合わせる関数
	AdjustTextureSizeToImage();
}

// 頂点データ作成関数
void SpriteInstance::CreateVertexData() {

	DirectXPlatform* dxPlatform = mSpriteManager->GetDirectXPlatform();

	// VertexResourceを作る(矩形なので頂点4つ)
	mVertexResource = dxPlatform->CreateBufferResource(sizeof(VertexData) * 4);

	// IndexResourceを作る(三角形2枚なのでインデックス6つ)
	mIndexResource = dxPlatform->CreateBufferResource(sizeof(uint32_t) * 6);

	// VertexBufferViewを作成する(値を設定するだけ)
	// リソースの先頭アドレスから使う
	mVertexBufferView.BufferLocation = mVertexResource->GetGPUVirtualAddress();

	// 使用するリソースのサイズは頂点4つ分
	mVertexBufferView.SizeInBytes = sizeof(VertexData) * 4;

	// 1頂点あたりのサイズ
	mVertexBufferView.StrideInBytes = sizeof(VertexData);

	// IndexBufferViewを作成する(値を設定するだけ)
	mIndexBufferView.BufferLocation = mIndexResource->GetGPUVirtualAddress();
	mIndexBufferView.SizeInBytes = sizeof(uint32_t) * 6;

	// uint32_tなのでR32_UINT
	mIndexBufferView.Format = DXGI_FORMAT_R32_UINT;

	// VertexResourceにデータを書き込むためのアドレスを取得してvertexDataに割り当てる
	mVertexResource->Map(0, nullptr, reinterpret_cast<void**>(&mVertexData));

	// IndexResourceにデータを書き込むためのアドレスを取得してindexDataに割り当てる
	mIndexResource->Map(0, nullptr, reinterpret_cast<void**>(&mIndexData));
}

// マテリアルデータ作成関数
void SpriteInstance::CreateMaterialData() {

	DirectXPlatform* dxPlatform = mSpriteManager->GetDirectXPlatform();

	// Sprite用のMaterialResourceを作る
	mMaterialResource = dxPlatform->CreateBufferResource(sizeof(Material));

	// 書き込むためのアドレスを取得する
	mMaterialResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&mMaterialData));

	// マテリアルデータの初期値を書き込む //

	// 白色にする
	mMaterialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);

	// SpriteはLightingしないのでfalseにする
	mMaterialData->enableLighting = false;

	mMaterialData->uvTransform = MathUtils::MakeIdentity4x4();
}

// 座標変換リソース作成関数
void SpriteInstance::CreateTransformationMatrixData() {

	DirectXPlatform* dxPlatform = mSpriteManager->GetDirectXPlatform();

	// Sprite用もWVP用と同様にMatrix4x4 2つ分 のサイズ(128バイト)を用意する
	mTransformationMatrixResource = dxPlatform->CreateBufferResource(sizeof(TransformationMatrix));

	// 書き込むためのアドレスを取得
	mTransformationMatrixResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&mTransformationMatrixData));

	// 1つ目の行列(wvp用)に単位行列を書き込む
	mTransformationMatrixData->wvp = MathUtils::MakeIdentity4x4();

	// 2つ目の行列(world用)にも単位行列を書き込む
	mTransformationMatrixData->world = MathUtils::MakeIdentity4x4();
}

// テクスチャサイズをイメージに合わせる関数
void SpriteInstance::AdjustTextureSizeToImage() {

	// テクスチャのメタデータを取得する
	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetadata(mTextureIndex);

	// 切り出しサイズをイメージのサイズに合わせる
	mTextureSize.x = static_cast<float>(metadata.width);
	mTextureSize.y = static_cast<float>(metadata.height);

	// メタデータからテクスチャの幅と高さを取得してSpriteのサイズに反映させる
	mSize = mTextureSize;
}
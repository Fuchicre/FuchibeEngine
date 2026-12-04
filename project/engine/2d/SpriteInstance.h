#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>
#include "MathUtils.h"

// 前方宣言
class SpriteManager;

class SpriteInstance {
public:
	// 頂点データ
	struct VertexData {
		Vector4 position;
		Vector2 texcoord;
		Vector3 normal;
	};

	// マテリアル
	struct Material {
		Vector4 color;
		int32_t enableLighting;
		float padding[3];
		Matrix4x4 uvTransform;
	};

	// TransformationMatrix
	struct TransformationMatrix {
		Matrix4x4 wvp;
		Matrix4x4 world;
	};

	// Spriteの座標・回転・拡縮
	Transform transform{
		{ 640.0f, 360.0f, 1.0f },
		{ 0.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 0.0f }
	};

	// 初期化関数
	void Initialize(SpriteManager* spriteManager, uint32_t textureIndex = UINT32_MAX);

	// 更新関数
	void Update();

	// 描画関数
	void Draw();

	// テクスチャ変更関数
	void ChangeTexture(std::string textureFilePath);

	// 座標のgetter
	const Vector2& GetPosition() const { return mPosition; }

	// 座標のsetter
	void SetPosition(const Vector2& position) { this->mPosition = position; }

	// 回転のgetter
	float GetRotation() const { return mRotation; }

	// 回転のsetter
	void SetRotation(float rotation) { this->mRotation = rotation; }

	// 色のgetter
	const Vector4& GetColor() const { return materialData->color; }

	// 色のsetter
	void SetColor(const Vector4& color) { materialData->color = color; }

	// UVTransformのgetter
	const Matrix4x4& GetUvTransform() const { return materialData->uvTransform; }

	// UVTransformのsetter
	void SetUvTransform(const Matrix4x4& uvTransform) { materialData->uvTransform = uvTransform; }

	// サイズのgetter
	Vector2 GetSize() const { return mSize; }

	// サイズのsetter
	void SetSize(const Vector2& size) { this->mSize = size; }

	// アンカーポイントのgetter
	const Vector2& GetAnchorPoint() const { return mAnchorPoint; }

	// アンカーポイントのsetter
	void SetAnchorPoint(const Vector2& anchorPoint) { this->mAnchorPoint = anchorPoint; }

	// 左右フリップのgetter
	bool GetFlipX() const { return mIsFlipX; }

	// 左右フリップのsetter
	void SetFlipX(bool isFlipX) { mIsFlipX = isFlipX; }

	// 上下フリップのgetter
	bool GetFlipY() const { return mIsFlipY; }

	// 上下フリップのsetter
	void SetFlipY(bool isFlipY) { mIsFlipY = isFlipY; }

	// テクスチャ左上座標のgetter
	const Vector2& GetTextureLeftTop() const { return mTextureLeftTop; }

	// テクスチャ切り出しサイズのgetter
	const Vector2& GetTextureSize() const { return mTextureSize; }

	// テクスチャ左上座標のsetter
	void SetTextureLeftTop(const Vector2& leftTop) { mTextureLeftTop = leftTop; }

	// テクスチャ切り出しサイズのsetter
	void SetTextureSize(const Vector2& size) { mTextureSize = size; }

private:
	// 頂点データ作成関数
	void CreateVertexData();

	// マテリアルデータ作成関数
	void CreateMaterialData();

	// 座標変換リソース作成関数
	void CreateTransformationMatrixData();

	// テクスチャサイズをイメージに合わせる関数
	void AdjustTextureSizeToImage();

private:
	SpriteManager* mSpriteManager = nullptr;
	Vector2 mPosition = { 0.0f, 0.0f };
	float mRotation = 0.0f;
	Vector2 mSize = { 640.0f, 360.0f };

	// バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource;

	// バッファリソース内のデータを指すポインタ
	VertexData* vertexData = nullptr;
	uint32_t* indexData = nullptr;
	Material* materialData = nullptr;
	TransformationMatrix* transformationMatrixData = nullptr;

	// バッファリソースの使い道を補足するバッファビュー
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
	D3D12_INDEX_BUFFER_VIEW indexBufferView{};

	// テクスチャ番号
	uint32_t mTextureIndex = 0;

	// アンカーポイント
	Vector2 mAnchorPoint = { 0.0f, 0.0f };

	// 左右フリップの反転フラグ
	bool mIsFlipX = false;

	// 上下フリップの反転フラグ
	bool mIsFlipY = false;

	// テクスチャ左上座標
	Vector2 mTextureLeftTop = { 0.0f, 0.0f };

	// テクスチャ切り出しサイズ
	Vector2 mTextureSize = { 100.0f, 100.0f };
};
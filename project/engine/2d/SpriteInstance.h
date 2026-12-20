#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>
#include "MathUtils.h"
#include "Material.h"
#include "VertexData.h"
#include "SpriteManager.h"

class SpriteInstance {
public:

	// 初期化関数
	void Initialize(SpriteManager* spriteManager, const std::string& textureFilePath = "");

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
	const Vector4& GetColor() const { return mMaterialData->color; }

	// 色のsetter
	void SetColor(const Vector4& color) { mMaterialData->color = color; }

	// UVTransformのgetter
	const Matrix4x4& GetUvTransform() const { return mMaterialData->uvTransform; }

	// UVTransformのsetter
	void SetUvTransform(const Matrix4x4& uvTransform) { mMaterialData->uvTransform = uvTransform; }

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

	// ブレンドモードのgetter
	BlendMode GetBlendMode() const { return mBlendMode; }

	// ブレンドモードのsetter
	void SetBlendMode(BlendMode blendMode) { mBlendMode = blendMode; }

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
	Microsoft::WRL::ComPtr<ID3D12Resource> mVertexResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> mIndexResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> mMaterialResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> mTransformationMatrixResource;

	// バッファリソース内のデータを指すポインタ
	VertexData* mVertexData = nullptr;
	uint32_t* mIndexData = nullptr;
	Material* mMaterialData = nullptr;
	TransformationMatrix* mTransformationMatrixData = nullptr;

	// バッファリソースの使い道を補足するバッファビュー
	D3D12_VERTEX_BUFFER_VIEW mVertexBufferView{};
	D3D12_INDEX_BUFFER_VIEW mIndexBufferView{};

	// テクスチャファイルパス
	std::string mTextureFilePath;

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

	// ブレンドモード
	BlendMode mBlendMode = kBlendModeNormal;
};
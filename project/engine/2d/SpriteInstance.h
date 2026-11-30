#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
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
	void Initialize(SpriteManager* spriteManager);

	// 更新関数
	void Update();

	// 描画関数
	void Draw();

private:
	// 頂点データ作成関数
	void CreateVertexData();

	// マテリアルデータ作成関数
	void CreateMaterialData();

	// 座標変換リソース作成関数
	void CreateTransformationMatrixData();

private:
	SpriteManager* mSpriteManager = nullptr;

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
};
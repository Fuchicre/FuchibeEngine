#pragma once
#include "MaterialData.h"
#include "ModelData.h"
#include <wrl.h>
#include <d3d12.h>
#include "Material.h"
#include "MathUtils.h"
#include "DirectionalLight.h"
#include "PointLight.h"
#include "CameraData.h"
#include "ModelInstance.h"

// 前方宣言
class MeshManager;

class MeshInstance {
public:

	// 単体モデル描画用の変換行列・色構造体
	struct ModelTransformationMatrix {
		Matrix4x4 wvp;
		Matrix4x4 world;
		Matrix4x4 worldInverseTranspose;
		Vector4 color;
	};

	// 初期化関数(srvIndexが0の場合はMeshManagerから自動採番する)
	void Initialize(MeshManager* meshManager, uint32_t srvIndex = 0);

	// 更新関数
	void Update(const Matrix4x4& viewProjectionMatrix, const Vector3& cameraWorldPosition);

	// 描画関数
	void Draw();

	// ModelInstanceのgetter / setter
	ModelInstance* GetModelInstance() const { return mModelInstance; }
	void SetModelInstance(ModelInstance* modelInstance) { this->mModelInstance = modelInstance; }

	// DirectionalLightデータのgetter
	DirectionalLight* GetDirectionalLightData() { return mDirectionalLightData; }

	// PointLightデータのgetter
	PointLight* GetPointLightData() { return mPointLightData; }

	// テクスチャ上書き用のsetter
	void SetTextureIndex(uint32_t textureIndex) {
		mOverrideTextureIndex = textureIndex;
		mUseOverrideTexture = true;
	}

	// クリア関数
	void ClearOverrideTexture();

	//=====================================
	// Transformの各項目のgetter / setter
	//=====================================

	const Vector3& GetScale() const { return mTransform.scale; }
	const Vector3& GetRotate() const { return mTransform.rotate; }
	const Vector3& GetTranslate() const { return mTransform.translate; }

	void SetScale(const Vector3& scale) { this->mTransform.scale = scale; }
	void SetRotate(const Vector3& rotate) { this->mTransform.rotate = rotate; }
	void SetTranslate(const Vector3& translate) { this->mTransform.translate = translate; }

	// モデルを検索してセットする関数
	void SetModel(const std::string& filePath);

private:

	// 座標変換リソース作成関数
	void CreateTransformationMatrixData();

	// 平行光源リソース作成関数
	void CreateDirectionalLightData();

	// 点光源リソース作成関数
	void CreatePointLightData();

	// カメラリソース作成関数
	void CreateCameraData();

private:
	// MeshManagerのポインタ
	MeshManager* mMeshManager = nullptr;

	// ModelInstanceのポインタ
	ModelInstance* mModelInstance = nullptr;

	// テクスチャ上書き設定
	bool mUseOverrideTexture = false;
	uint32_t mOverrideTextureIndex = 0;

	Transform mTransform{};

	// バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> mTransformationMatrixResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> mDirectionalLightResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> mPointLightResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> mCameraResource;

	// SRVインデックス
	uint32_t mSrvIndex = 0;

	// SRVのGPUハンドル
	D3D12_GPU_DESCRIPTOR_HANDLE mSrvHandleGPU{};

	// バッファリソース内のデータを指すポインタ
	ModelTransformationMatrix* mTransformationMatrixData = nullptr;
	DirectionalLight* mDirectionalLightData = nullptr;
	PointLight* mPointLightData = nullptr;
	CameraForGPU* mCameraData = nullptr;
};
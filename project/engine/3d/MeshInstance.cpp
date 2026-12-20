#include "MeshInstance.h"
#include <cassert>
#include "DirectXPlatform.h"
#include "SrvManager.h"
#include "MeshManager.h"
#include "ModelLibrary.h"
#include <cmath>

// 初期化関数
void MeshInstance::Initialize(MeshManager* meshManager, uint32_t srvIndex) {

	// 引数で受け取ってメンバ変数に記録する
	this->mMeshManager = meshManager;
	SrvManager* srvManager = mMeshManager->GetSrvManager();
	if (srvIndex == UINT32_MAX) {
		assert(srvManager->UpperLimitCheck());
		this->mSrvIndex = srvManager->Allocate();
	} else {
		this->mSrvIndex = srvIndex;
	}

	// 座標変換リソース作成
	CreateTransformationMatrixData();

	// 平行光源リソース作成
	CreateDirectionalLightData();

	// 点光源リソース作成
	CreatePointLightData();

	// カメラリソース作成
	CreateCameraData();

	// Transformを初期化する
	mTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
}

// 更新関数
void MeshInstance::Update(const Matrix4x4& viewProjectionMatrix, const Vector3& cameraWorldPosition) {

	// カメラのワールド座標を定数バッファに書き込む
	mCameraData->worldPosition = cameraWorldPosition;

	// 逆行列のゼロ除算(assert)を防ぐため、スケールが0の軸は極小値に補正する
	Vector3 safeScale = mTransform.scale;
	if (std::abs(safeScale.x) < 0.0001f) { safeScale.x = (safeScale.x < 0.0f) ? -0.0001f : 0.0001f; }
	if (std::abs(safeScale.y) < 0.0001f) { safeScale.y = (safeScale.y < 0.0f) ? -0.0001f : 0.0001f; }
	if (std::abs(safeScale.z) < 0.0001f) { safeScale.z = (safeScale.z < 0.0f) ? -0.0001f : 0.0001f; }

	// ワールド行列の計算
	Matrix4x4 worldMatrix = MathUtils::MakeAffineMatrix(safeScale, mTransform.rotate, mTransform.translate);

	// 変換行列・色データをStructuredBufferに書き込む
	mTransformationMatrixData->wvp = MathUtils::Multiply(worldMatrix, viewProjectionMatrix);
	mTransformationMatrixData->world = worldMatrix;
	mTransformationMatrixData->worldInverseTranspose = MathUtils::Transpose(MathUtils::Inverse(worldMatrix));
	mTransformationMatrixData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
}

// 描画関数
void MeshInstance::Draw() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();
	SrvManager* srvManager = mMeshManager->GetSrvManager();

	// コマンドリストの取得
	ID3D12GraphicsCommandList* commandList = dxPlatform->GetCommandList();

	// 座標変換・色データを読むためにStructuredBufferのSRVを設定する
	srvManager->SetGraphicsRootDescriptorTable(1, mSrvIndex);

	// DirectionalLight用のCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(3, mDirectionalLightResource->GetGPUVirtualAddress());

	// Camera用のCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(4, mCameraResource->GetGPUVirtualAddress());

	// PointLight用のCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(5, mPointLightResource->GetGPUVirtualAddress());

	// 3Dモデルが割り当てられていれば描画する
	if (mModelInstance) {
		if (mUseOverrideTexture) {
			mModelInstance->Draw(mOverrideTextureFilePath);
		} else {
			mModelInstance->Draw();
		}
	}
}

// 上書きテクスチャ解除関数
void MeshInstance::ClearOverrideTexture() {
	mUseOverrideTexture = false;
}

// モデルを検索してセットする関数
void MeshInstance::SetModel(const std::string& filePath) {
	mModelInstance = ModelLibrary::GetInstance()->FindModel(filePath);
	// モデル切り替え時はテクスチャの上書き設定を解除する
	mUseOverrideTexture = false;
}

// 座標変換リソース作成関数
void MeshInstance::CreateTransformationMatrixData() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();
	SrvManager* srvManager = mMeshManager->GetSrvManager();

	// StructuredBuffer用のリソースを作成
	mTransformationMatrixResource = dxPlatform->CreateBufferResource(sizeof(ModelTransformationMatrix));

	// 書き込むためのアドレスを取得
	mTransformationMatrixResource->Map(0, nullptr, reinterpret_cast<void**>(&mTransformationMatrixData));

	// 単位行列と初期色を書き込んでおく
	mTransformationMatrixData->wvp = MathUtils::MakeIdentity4x4();
	mTransformationMatrixData->world = MathUtils::MakeIdentity4x4();
	mTransformationMatrixData->worldInverseTranspose = MathUtils::MakeIdentity4x4();
	mTransformationMatrixData->color = { 1.0f, 1.0f, 1.0f, 1.0f };

	// StructuredBuffer用のSRVを作成
	srvManager->CreateSRVForStructuredBuffer(
		mSrvIndex,
		mTransformationMatrixResource.Get(),
		1,
		static_cast<UINT>(sizeof(ModelTransformationMatrix)));

	// GPUハンドルを保持
	mSrvHandleGPU = srvManager->GetSRVGPUDescriptorHandle(mSrvIndex);
}

// 平行光源リソース作成関数
void MeshInstance::CreateDirectionalLightData() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();

	// DirectionalLight用のResourceを作る
	mDirectionalLightResource = dxPlatform->CreateBufferResource(sizeof(DirectionalLight));

	// 書き込むためのアドレスを取得する
	mDirectionalLightResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&mDirectionalLightData));

	// 構造体の各メンバにデータを代入する
	mDirectionalLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	mDirectionalLightData->direction = { 0.0f, -1.0f, 0.0f };

	// 正規化する
	mDirectionalLightData->direction = MathUtils::Normalize(mDirectionalLightData->direction);
	mDirectionalLightData->intensity = 1.0f;
}

// 点光源リソース作成関数
void MeshInstance::CreatePointLightData() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();

	// PointLight用のResourceを作る
	mPointLightResource = dxPlatform->CreateBufferResource(sizeof(PointLight));

	// 書き込むためのアドレスを取得する
	mPointLightResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&mPointLightData));

	// 構造体の各メンバにデータを代入する
	mPointLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	mPointLightData->position = { 0.0f, 2.0f, 0.0f };
	mPointLightData->intensity = 1.0f;
	mPointLightData->radius = 10.0f;
	mPointLightData->decay = 1.0f;
}

// カメラリソース作成関数
void MeshInstance::CreateCameraData() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();

	// Camera用のResourceを作る
	mCameraResource = dxPlatform->CreateBufferResource(sizeof(CameraForGPU));

	// 書き込むためのアドレスを取得する
	mCameraResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&mCameraData));

	// 初期値を代入する
	mCameraData->worldPosition = { 0.0f, 0.0f, 0.0f };
}
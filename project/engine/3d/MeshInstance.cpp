#include "MeshInstance.h"
#include <cassert>
#include "DirectXPlatform.h"
#include "MeshManager.h"
#include "TextureManager.h"
#include "WindowsApi.h"
#include "ModelLibrary.h"
#include <cmath>

// 初期化関数
void MeshInstance::Initialize(MeshManager* meshManager, uint32_t srvIndex) {

	// 引数で受け取ってメンバ変数に記録する
	this->mMeshManager = meshManager;
	this->mSrvIndex = (srvIndex == 0) ? meshManager->GetDirectXPlatform()->AllocateSrvIndex() : srvIndex;

	// 座標変換リソース作成
	CreateTransformationMatrixData();

	// 平行光源リソース作成
	CreateDirectionalLightData();

	// 点光源リソース作成
	CreatePointLightData();

	// カメラリソース作成
	CreateCameraData();

	// Transform変数を作成する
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

	// 変換行列・色データを定数バッファ(StructuredBuffer)に書き込む
	mTransformationMatrixData->wvp = MathUtils::Multiply(worldMatrix, viewProjectionMatrix);
	mTransformationMatrixData->world = worldMatrix;
	mTransformationMatrixData->worldInverseTranspose = MathUtils::Transpose(MathUtils::Inverse(worldMatrix));
	mTransformationMatrixData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
}

// 描画関数
void MeshInstance::Draw() {

	DirectXPlatform* dxPlatform = mMeshManager->GetDirectXPlatform();

	// コマンドリストの取得
	ID3D12GraphicsCommandList* commandList = dxPlatform->GetCommandList();

	// instancing用のDataを読むためにStructuredBufferのSRVを設定する
	commandList->SetGraphicsRootDescriptorTable(1, mSrvHandleGPU);

	// DirectionalLight用のCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(3, mDirectionalLightResource->GetGPUVirtualAddress());

	// Camera用のCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(4, mCameraResource->GetGPUVirtualAddress());

	// PointLight用のCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(5, mPointLightResource->GetGPUVirtualAddress());

	// 3Dモデルが割り当てられていれば描画する
	if (mModelInstance) {
		if (mUseOverrideTexture) {
			mModelInstance->Draw(mOverrideTextureIndex);
		} else {
			mModelInstance->Draw();
		}
	}
}

// クリア関数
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

	// StructuredBuffer用のリソースを作成
	mTransformationMatrixResource = dxPlatform->CreateBufferResource(sizeof(ModelTransformationMatrix));

	// 書き込むためのアドレスを取得
	mTransformationMatrixResource->Map(0, nullptr, reinterpret_cast<void**>(&mTransformationMatrixData));

	// 単位行列を書き込んでおく
	mTransformationMatrixData->wvp = MathUtils::MakeIdentity4x4();
	mTransformationMatrixData->world = MathUtils::MakeIdentity4x4();
	mTransformationMatrixData->worldInverseTranspose = MathUtils::MakeIdentity4x4();
	mTransformationMatrixData->color = { 1.0f, 1.0f, 1.0f, 1.0f };

	// StructuredBuffer用のSRVを作成
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
	srvDesc.Buffer.FirstElement = 0;
	srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
	srvDesc.Buffer.NumElements = 1;
	srvDesc.Buffer.StructureByteStride = sizeof(ModelTransformationMatrix);
	dxPlatform->GetDevice()->CreateShaderResourceView(mTransformationMatrixResource.Get(), &srvDesc, dxPlatform->GetSRVCPUDescriptorHandle(mSrvIndex));

	// GPUハンドルを保持
	mSrvHandleGPU = dxPlatform->GetSRVGPUDescriptorHandle(mSrvIndex);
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
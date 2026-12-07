#pragma once
#include "MaterialData.h"
#include "ModelData.h"
#include <wrl.h>
#include <d3d12.h>
#include "Material.h"
#include "MathUtils.h"
#include "DirectionalLight.h"
#include "CameraData.h"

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

	// 初期化関数
	void Initilize(MeshManager* meshManager, uint32_t srvIndex = 6);

	// 更新関数
	void Update();

	// 描画関数
	void Draw();

private:

	// mtlファイルを読み取る関数
	static MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);

	// objファイルを読み取る関数
	static ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);

	// 頂点データ作成関数
	void CreateVertexData();

	// マテリアルデータ作成関数
	void CreateMaterialData();

	// 座標変換リソース作成関数
	void CreateTransformationMatrixData();

	// 平行光源リソース作成関数
	void CreateDirectionalLightData();

	// カメラリソース作成関数
	void CreateCameraData();

private:
	// MeshManagerのポインタ
	MeshManager* mMeshManager = nullptr;

	// objファイルのデータ
	ModelData modelData;

	Transform transform{};
	Transform cameraTransform{};

	// バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource;
	Microsoft::WRL::ComPtr<ID3D12Resource> cameraResource;

	// SRVインデックス
	uint32_t mSrvIndex = 6;

	// SRVのGPUハンドル
	D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU{};

	// バッファリソース内のデータを指すポインタ
	VertexData* vertexData = nullptr;
	Material* materialData = nullptr;
	ModelTransformationMatrix* transformationMatrixData = nullptr;
	DirectionalLight* directionalLightData = nullptr;
	CameraForGPU* cameraData = nullptr;

	// バッファリソースの使い道を補足するバッファビュー
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
};
#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include <random>
#include <cstdint>
#include <list>
#include <string>
#include "MathUtils.h"
#include "SpriteManager.h"
#include "VertexData.h"
#include "Material.h"

// 前方宣言
class DirectXPlatform;
class SrvManager;

// パーティクル
struct Particle {
	Transform transform;
	Vector3 velocity;
	Vector4 color;
	// 生存可能な時間
	float lifeTime;
	// 発生してからの経過時間
	float currentTime;
};

// GPUへ転送するデータ用のパーティクル構造体
struct ParticleForGPU {
	Matrix4x4 wvp;
	Matrix4x4 world;
	Matrix4x4 worldInverseTranspose;
	Vector4 color;
};

// エミッタ構造体
struct Emitter {
	// エミッタのTransform
	Transform transform;
	// 発生数
	uint32_t count;
	// 発生頻度
	float frequency;
	// 頻度用時刻
	float frequencyTime;
};

// 風を表現するField
struct AccelerationField {
	// 加速度
	Vector3 acceleration;
	// 範囲
	AABB area;
};

class ParticleManager {
public:

	// AABBとPointの衝突判定関数
	bool IsCollision(const AABB& aabb, const Vector3& point);

	// パーティクル生成関数
	Particle MakeNewParticle(const Vector3& translate = { 0.0f, 0.0f, 0.0f });

	// Emitterでパーティクルを生成して内部リストに追加する関数
	void Emit(const Emitter& emitter);

	// 初期化関数(descriptorIndexがUINT32_MAXの場合はSrvManagerから自動採番する)
	void Initialize(DirectXPlatform* dxPlatform, SrvManager* srvManager, uint32_t descriptorIndex = UINT32_MAX);

	// 更新関数
	void Update(const Matrix4x4& viewProjectionMatrix, const Matrix4x4& cameraMatrix, const Transform& currentTransform, float kDeltaTime);

	// 描画関数
	void Draw(BlendMode blendMode = kBlendModeAdd);

	// パーティクルを全削除して再生成(リセット)する関数
	void ResetParticles();

	// パーティクルを1個追加する関数
	void AddParticle(const Particle& particle) { mParticles.push_back(particle); }

	// ゲッター・セッター
	uint32_t GetNumInstance() const { return mNumInstance; }
	bool GetIsParticlesUpdate() const { return mIsParticlesUpdate; }
	bool* GetIsParticlesUpdatePtr() { return &mIsParticlesUpdate; }
	bool GetUseBillboard() const { return mUseBillboard; }
	bool* GetUseBillboardPtr() { return &mUseBillboard; }

	// AccelerationFieldのゲッター・セッター
	bool GetUseAccelerationField() const { return mUseAccelerationField; }
	bool* GetUseAccelerationFieldPtr() { return &mUseAccelerationField; }
	AccelerationField& GetAccelerationField() { return mAccelerationField; }

	// テクスチャファイルパスのゲッター・セッター
	void SetTextureFilePath(const std::string& textureFilePath) { mTextureFilePath = textureFilePath; }
	const std::string& GetTextureFilePath() const { return mTextureFilePath; }

	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU() const { return mInstancingSrvHandleGPU; }

private:

	// ルートシグネチャの作成関数
	void CreateRootSignature();

	// グラフィックスパイプラインの生成関数
	void CreateGraphicsPipelineState();

	// 板ポリゴン頂点データの作成関数
	void CreateVertexData();

	// マテリアルデータの作成関数
	void CreateMaterialData();

public:
	// インスタンス最大数
	static const uint32_t kNumMaxInstance = 100;

private:
	// DirectXPlatformのポインタ
	DirectXPlatform* mDxPlatform = nullptr;

	// SrvManagerのポインタ
	SrvManager* mSrvManager = nullptr;

	// ルートシグネチャとパイプラインステート
	Microsoft::WRL::ComPtr<ID3D12RootSignature> mRootSignature = nullptr;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> mGraphicsPipelineStates[kCountOfBlendMode] = {};

	// 板ポリゴン頂点リソースとビュー
	Microsoft::WRL::ComPtr<ID3D12Resource> mVertexResource = nullptr;
	D3D12_VERTEX_BUFFER_VIEW mVertexBufferView{};

	// マテリアルリソースとデータポインタ
	Microsoft::WRL::ComPtr<ID3D12Resource> mMaterialResource = nullptr;
	Material* mMaterialData = nullptr;

	// 使用するテクスチャのファイルパス
	std::string mTextureFilePath;

	// 乱数生成器
	std::mt19937 mRandomEngine;

	// インスタンスのリスト
	std::list<Particle> mParticles;

	// インスタンスのTransformMatrixリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> mInstancingResource;
	ParticleForGPU* mInstancingData = nullptr;

	// Instancing用のSRVインデックス
	uint32_t mInstancingSrvIndex = 0;

	// SRVのGPUハンドル
	D3D12_GPU_DESCRIPTOR_HANDLE mInstancingSrvHandleGPU{};

	// 描画すべきインスタンス数
	uint32_t mNumInstance = 0;

	// パーティクルの移動更新フラグ(初期値は false = 停止中)
	bool mIsParticlesUpdate = false;

	// ビルボードを使用するかどうかのフラグ(初期値は true)
	bool mUseBillboard = true;

	// AccelerationField(風/加速度)を使用するかどうかのフラグ(初期値は false = オフ)
	bool mUseAccelerationField = false;

	// AccelerationFieldのインスタンス
	AccelerationField mAccelerationField{};
};
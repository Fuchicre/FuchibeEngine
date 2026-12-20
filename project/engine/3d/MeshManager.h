#pragma once
#include "DirectXPlatform.h"
#include "SpriteManager.h"

// 前方宣言
class SrvManager;

class MeshManager {

public:

	// 初期化関数
	void Initialize(DirectXPlatform* directXPlatform, SrvManager* srvManager);

	// DirectXPlatformのゲッター
	DirectXPlatform* GetDirectXPlatform() const { return mDxPlatform; }

	// SrvManagerのゲッター
	SrvManager* GetSrvManager() const { return mSrvManager; }

	// 共通描画設定関数
	void GeneralDrawingSettings(BlendMode blendMode = kBlendModeNormal);

private:

	// ルートシグネチャの作成関数
	void CreateRootSignature();

	// グラフィックスパイプラインの生成関数
	void CreateGraphicsPipelineState();

private:
	// DirectXPlatformのポインタ
	DirectXPlatform* mDxPlatform{};

	// SrvManagerのポインタ
	SrvManager* mSrvManager = nullptr;

	Microsoft::WRL::ComPtr<ID3D12RootSignature> mRootSignature = nullptr;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> mGraphicsPipelineStates[kCountOfBlendMode] = {};
};
#pragma once
#include <cstdint>
#include "DirectXPlatform.h"
#include "SpriteManager.h"

class MeshManager {

public:

	// 初期化関数
	void Initialize(DirectXPlatform* directXPlatform);

	// DirectXPlatformのゲッター
	DirectXPlatform* GetDirectXPlatform() const { return mDxPlatform; }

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

	Microsoft::WRL::ComPtr<ID3D12RootSignature> mRootSignature = nullptr;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> mGraphicsPipelineStates[kCountOfBlendMode] = {};
};
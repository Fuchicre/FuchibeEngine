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

	// 共通描画設定
	void GeneralDrawingSettings(BlendMode blendMode = kBlendModeNormal);

	// SRVインデックスの自動割り当て関数
	uint32_t AllocateSrvIndex() {
		// パーティクルマネージャーが使用しているインデックス(10)はスキップする
		if (mNextSrvIndex == 10) {
			++mNextSrvIndex;
		}
		return mNextSrvIndex++;
	}

private:

	// ルートシグネチャの作成関数
	void CreateRootSignature();

	// グラフィックスパイプラインの生成関数
	void CreateGraphicsPipelineState();

private:
	// DirectXPlatformのポインタ
	DirectXPlatform* mDxPlatform;

	// 次に割り当てるSRVインデックス
	uint32_t mNextSrvIndex = 6;

	Microsoft::WRL::ComPtr<ID3D12RootSignature> mRootSignature = nullptr;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> mGraphicsPipelineStates[kCountOfBlendMode] = {};
};
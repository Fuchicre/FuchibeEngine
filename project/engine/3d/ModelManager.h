#pragma once
#include "DirectXPlatform.h"

// 前方宣言
class SrvManager;

class ModelManager {

public:

	// 初期化関数
	void Initialize(DirectXPlatform* dxPlatform, SrvManager* srvManager);

	// DirectXPlatformのgetter
	DirectXPlatform* GetDxPlatform() const { return mDxPlatform; }

	// SrvManagerのgetter
	SrvManager* GetSrvManager() const { return mSrvManager; }

private:

	// DirectXPlatformのポインタ
	DirectXPlatform* mDxPlatform = nullptr;

	// SrvManagerのポインタ
	SrvManager* mSrvManager = nullptr;
};
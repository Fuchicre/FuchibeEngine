#pragma once
#include "DirectXPlatform.h"

class ModelManager {

public:

	// 初期化関数
	void Initilize(DirectXPlatform* dxPlatform);

	// DirectXPlatformのgetter
	DirectXPlatform* GetDxPlatform() const { return mDxPlatform; }

private:

	// DirectXPlatformのポインタ
	DirectXPlatform* mDxPlatform = nullptr;
};
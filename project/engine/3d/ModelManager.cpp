#include "ModelManager.h"
#include <cassert>

// 初期化関数
void ModelManager::Initialize(DirectXPlatform* dxPlatform, SrvManager* srvManager) {

	assert(dxPlatform);
	assert(srvManager);

	// 引数で受け取ってメンバ変数に記録する
	mDxPlatform = dxPlatform;
	mSrvManager = srvManager;
}
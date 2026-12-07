#pragma once
#include "MathUtils.h"

// マテリアルデータ
struct MaterialData {
	std::string textureFilePath;
	// テクスチャ番号を保存する変数
	uint32_t textureIndex = 0;
};
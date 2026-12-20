#pragma once
#include "MathUtils.h"

// マテリアル
struct Material {
	// マテリアルの色
	Vector4 color;
	// ライティング有効フラグ
	int32_t enableLighting;
	// 16バイト境界合わせ用パディング
	float padding[3];
	// UV変換行列
	Matrix4x4 uvTransform;
	// 光沢度
	float shininess;
	// 鏡面反射タイプ(0: None, 1: Phong, 2: Blinn-Phong)
	int32_t specularType;
};
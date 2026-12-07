#pragma once
#include "MathUtils.h"

// マテリアル
struct Material {
	Vector4 color;
	int32_t enableLighting;
	float padding[3];
	Matrix4x4 uvTransform;
	// 光沢度
	float shininess;
	// 鏡面反射タイプ(0: None, 1: Phong, 2: Blinn-Phong)
	int32_t specularType;
};
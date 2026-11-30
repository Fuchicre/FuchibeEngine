#pragma once
#include "MathUtils.h"

// 平行光源
struct DirectionalLight {
	// ライトの色
	Vector4 color;
	// ライトの向き
	Vector3 direction;
	// 輝度(明るさ)
	float intensity;
};
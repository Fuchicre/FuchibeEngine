#pragma once
#include "MathUtils.h"

struct PointLight {
	// ライトの色
	Vector4 color;
	// ライトの位置
	Vector3 position;
	// 輝度
	float intensity;
	// ライトが届く最大距離
	float radius;
	// 減衰率
	float decay;
	// 16バイト境界合わせ用パディング
	float padding[2];
};
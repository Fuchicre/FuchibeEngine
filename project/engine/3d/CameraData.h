#pragma once
#include "MathUtils.h"

struct Camera {
	Vector3 pos;
};

struct CameraForGPU {
	Vector3 worldPosition;
};

class CameraData {
public:
	static Camera mCamera;
};
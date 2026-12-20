#pragma once
#include <algorithm>
#include <cmath>
#include "MathUtils.h"

// イージングの種類
enum Type { EASE_IN, EASE_OUT, EASE_IN_OUT, EASE_IN_BACK, EASE_OUT_BACK, EASE_IN_QUART, EASE_OUT_QUART, EASE_IN_OUT_QUART };

// イージングの状態
struct State {

	Vector3 start;
	Vector3 end;

	// イージングの現在のフレーム数
	float currentFrame;

	// イージングの終了フレーム数
	float endFrame;

	bool isActive;
	Type type;

	// 初期化関数
	void Initialize();

	// 更新関数
	void FrameCountUp();

	// 現在の補間された座標を計算して返す関数
	Vector3 GetCurrentPosition();
};

class Easing {
public:
	// 線形補間(float)
	static float Lerp(float start, float end, float frame);
	// 線形補間(Vector3)
	static Vector3 Lerp(const Vector3& start, const Vector3& end, float frame);
	// イーズイン(Sine)
	static float EaseIn(float t);
	// イーズアウト(Sine)
	static float EaseOut(float t);
	// イーズインアウト(Sine)
	static float EaseInOut(float t);
	// イーズインバック
	static float EaseInBack(float t);
	// イーズアウトバック
	static float EaseOutBack(float t);
	// イーズイン(4次)
	static float EaseInQuart(float t);
	// イーズアウト(4次)
	static float EaseOutQuart(float t);
	// イーズインアウト(4次)
	static float EaseInOutQuart(float t);
};
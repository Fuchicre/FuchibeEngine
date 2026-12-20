#include "Input.h"
#include <cassert>
#include <cstring>
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

/// <summary>
/// DirectInputおよびキーボード・マウスデバイスの初期化処理
/// </summary>
void Input::Initialize(WindowsApi* windowsApi) {

	// 借りてきたWindowsApiのインスタンスを記録する
	this->mWindowsApi = windowsApi;

	//=========================
	// DirectInput全体の初期化
	//=========================

#pragma region DirectInput全体の初期化

	// HRESULT型の変数
	HRESULT hr;

	//==============================
	// DirectInputのインスタンス生成
	//==============================

#pragma region DirectInputのインスタンス生成

	// DirectInputのAPIを呼び出して、全体の管理オブジェクト(システム)を作成
	hr = DirectInput8Create(
		// アプリケーションのインスタンスハンドル
		mWindowsApi->GetHInstance(),
		// 使用するDirectInputのバージョン
		DIRECTINPUT_VERSION,
		// 使用したいインタフェースのID
		IID_IDirectInput8,
		// 生成されたオブジェクトを受け取るポインタへのアドレス
		(void**)&mDirectInput,
		// COMオブジェクトの集約用(通常はnullptr)
		nullptr
	);

	// 初期化が成功したかをチェック。失敗した場合はプログラムを停止させる
	assert(SUCCEEDED(hr));

#pragma endregion

	//=========================
	// キーボードデバイスの生成
	//=========================

#pragma region キーボードデバイスの生成

	hr = mDirectInput->CreateDevice(
		// キーボードを指定するための定義済みの識別子
		GUID_SysKeyboard,
		// 生成されたデバイスオブジェクトを受け取るポインタへのアドレス
		&mKeyboard,
		// COMオブジェクトの集約用(通常はnullptr)
		nullptr
	);
	assert(SUCCEEDED(hr));

#pragma endregion

	//================================
	// 入力データ形式のセット(キーボード)
	//================================

#pragma region 入力データ形式のセット(キーボード)

	// 標準形式
	hr = mKeyboard->SetDataFormat(&c_dfDIKeyboard);
	assert(SUCCEEDED(hr));

#pragma endregion

	//================================
	// 排他制御レベルのセット(キーボード)
	//================================

#pragma region 排他制御レベルのセット(キーボード)

	hr = mKeyboard->SetCooperativeLevel(
		// ウィンドウハンドル
		mWindowsApi->GetHwnd(),
		// 前面・非排他・Windowsキーを無効
		DISCL_FOREGROUND | DISCL_NONEXCLUSIVE | DISCL_NOWINKEY
	);
	assert(SUCCEEDED(hr));

#pragma endregion

	//=====================
	// マウスデバイスの生成
	//=====================

#pragma region マウスデバイスの生成

	hr = mDirectInput->CreateDevice(
		GUID_SysMouse,
		&mMouse,
		nullptr
	);
	assert(SUCCEEDED(hr));

#pragma endregion

	//==========================================
	// 入力データ形式のセット(拡張マウスフォーマット)
	//==========================================

#pragma region 入力データ形式のセット(拡張マウスフォーマット)

	hr = mMouse->SetDataFormat(&c_dfDIMouse2);
	assert(SUCCEEDED(hr));

#pragma endregion

	//=============================
	// 排他制御レベルのセット(マウス)
	//=============================

#pragma region 排他制御レベルのセット(マウス)

	hr = mMouse->SetCooperativeLevel(
		mWindowsApi->GetHwnd(),
		DISCL_FOREGROUND | DISCL_NONEXCLUSIVE
	);
	assert(SUCCEEDED(hr));

#pragma endregion
#pragma endregion

}

/// <summary>
/// 毎フレームの最初に入力状態を更新する処理
/// </summary>
void Input::Update() {

	// 新しい入力を得る前に、現在の入力状態を「1つ前のフレームの状態(mPreKey)」へ丸ごとコピーする
	// これにより、前フレームと現フレームの比較(トリガー判定)ができるようになる
	memcpy(mPreKey, mKey, sizeof(mKey));

	//======================
	// キーボード情報の更新
	//======================

	if (mKeyboard) {

		HRESULT hr = mKeyboard->GetDeviceState(sizeof(mKey), mKey);

		if (FAILED(hr)) {

			// デバイスの制御権が失われている場合は再取得を試みる
			if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) {
				mKeyboard->Acquire();
			}

			// 取得失敗時は入力状態をクリア(押しっぱなし誤作動の防止)
			memset(mKey, 0, sizeof(mKey));
		}
	}

	// マウスの前フレーム状態を保存
	mPreMouseState = mMouseState;

	//===================
	// マウス情報の更新
	//===================

	if (mMouse) {

		HRESULT hr = mMouse->GetDeviceState(sizeof(DIMOUSESTATE2), &mMouseState);

		if (FAILED(hr)) {

			// デバイスの制御権が失われている場合は再取得を試みる
			if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) {
				mMouse->Acquire();
			}

			// 取得失敗時は入力状態をクリア
			memset(&mMouseState, 0, sizeof(mMouseState));
		}
	}
}

/// <summary>
/// 解放処理
/// </summary>
void Input::Finalize() {

	// マウスデバイスが作られていれば解放する
	if (mMouse) {
		mMouse->Unacquire();
		mMouse.Reset();
	}

	// キーボードデバイスが作られていれば解放する
	if (mKeyboard) {
		// キーボードの制御権を明示的に手放す
		mKeyboard->Unacquire();
		// COMオブジェクトの参照カウントを減らし、メモリを解放する
		mKeyboard.Reset();
	}

	// DirectInputシステムが作られていれば解放する
	if (mDirectInput) {
		// COMオブジェクトの参照カウントを減らし、メモリを解放する
		mDirectInput.Reset();
	}
}

//=============================================================================
// 各種入力状態の判定関数群
// DirectInputの仕様上、状態データの「最上位ビット(0x80)」が立っていると「押されている」
//=============================================================================

/// <summary>
/// キーを押した状態か
/// </summary>
bool Input::IsPressKey(uint8_t keyCode) const {
	// 現在のフレームで、該当キーの最上位ビットが1(0x80とAND演算して0以外)なら押されている
	return (mKey[keyCode] & 0x80) != 0;
}

/// <summary>
/// キーを離した状態か
/// </summary>
bool Input::IsReleaseKey(uint8_t keyCode) const {
	// 現在のフレームで、該当キーの最上位ビットが0(0x80とAND演算して0)なら離されている
	return (mKey[keyCode] & 0x80) == 0;
}

/// <summary>
/// キーを押した瞬間か(トリガー処理)
/// </summary>
bool Input::IsTriggerKey(uint8_t keyCode) const {
	// 「前フレームで最上位ビットが0(押されていない)」かつ「現フレームで最上位ビットが1(押されている)」
	// この2つの条件が同時に満たされたとき、まさに「今押された瞬間」と判定する
	return ((mPreKey[keyCode] & 0x80) == 0) && ((mKey[keyCode] & 0x80) != 0);
}

/// <summary>
/// キーを離した瞬間か
/// </summary>
bool Input::IsReleaseTriggerKey(uint8_t keyCode) const {
	// 「前フレームで最上位ビットが1(押されていた)」かつ「現フレームで最上位ビットが0(離された)」
	// この2つの条件が同時に満たされたとき、まさに「今キーが指から離れた瞬間」と判定する
	return ((mPreKey[keyCode] & 0x80) != 0) && ((mKey[keyCode] & 0x80) == 0);
}

/// <summary>
/// マウスボタンを押した状態か
/// </summary>
bool Input::IsPressMouse(int32_t buttonNumber) const {
	if (buttonNumber < 0 || buttonNumber >= 8) {
		return false;
	}
	return (mMouseState.rgbButtons[buttonNumber] & 0x80) != 0;
}

/// <summary>
/// マウスボタンが押された瞬間か
/// </summary>
bool Input::IsTriggerMouse(int32_t buttonNumber) const {
	if (buttonNumber < 0 || buttonNumber >= 8) {
		return false;
	}
	return ((mPreMouseState.rgbButtons[buttonNumber] & 0x80) == 0) && ((mMouseState.rgbButtons[buttonNumber] & 0x80) != 0);
}

/// <summary>
/// マウスの移動量およびホイール回転量を取得する
/// </summary>
Input::MouseMove Input::GetMouseMove() const {
	MouseMove move;
	move.lX = mMouseState.lX;
	move.lY = mMouseState.lY;
	move.lZ = mMouseState.lZ;
	return move;
}
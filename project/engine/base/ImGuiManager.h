#pragma once
#include "WindowsApi.h"
#include "DirectXPlatform.h"
#include "SrvManager.h"
#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_dx12.h"
#include "externals/imgui/imgui_impl_win32.h"
#endif

class ImGuiManager {

public:

	// 初期化関数
	void Initialize([[maybe_unused]] WindowsApi* windowsApi, [[maybe_unused]] DirectXPlatform* dxPlatform, [[maybe_unused]] SrvManager* srvManager);

	// ImGui受付開始関数
	void Begin();

	// ImGui受付終了関数
	void End();

	// 描画関数
	void Draw();

	// 終了処理関数
	void Finalize();

private:

	// WindowsAPIのポインタ
	WindowsApi* mWindowsApi = nullptr;
	// DirectXPlatformのポインタ
	DirectXPlatform* mDxPlatform = nullptr;
	// SrvManagerのポインタ
	SrvManager* mSrvManager = nullptr;
};
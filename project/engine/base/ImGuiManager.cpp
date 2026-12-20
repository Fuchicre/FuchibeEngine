#include "ImGuiManager.h"
#include <cassert>

// 初期化関数
void ImGuiManager::Initialize(WindowsApi* windowsApi, DirectXPlatform* dxPlatform, SrvManager* srvManager) {

	assert(windowsApi);
	assert(dxPlatform);
	assert(srvManager);

	// 引数で受け取ってメンバ変数に記録する
	mWindowsApi = windowsApi;
	mDxPlatform = dxPlatform;
	mSrvManager = srvManager;

#ifdef USE_IMGUI
	// ImGuiのバージョンチェック
	IMGUI_CHECKVERSION();

	// ImGuiのコンテキストを生成する
	ImGui::CreateContext();

	// ImGuiのスタイルを設定する
	ImGui::StyleColorsDark();

	// win32用の初期化関数の呼び出し
	ImGui_ImplWin32_Init(mWindowsApi->GetHwnd());

	// DirectX12用の初期化情報
	ImGui_ImplDX12_InitInfo initInfo{};

	// 初期化情報を設定する
	initInfo.Device = mDxPlatform->GetDevice();
	initInfo.CommandQueue = mDxPlatform->GetCommandQueue();
	initInfo.NumFramesInFlight = static_cast<int>(mDxPlatform->GetSwapChainResourcesNum());
	initInfo.RTVFormat = mDxPlatform->GetRtvFormat();
	initInfo.DSVFormat = mDxPlatform->GetDsvFormat();
	initInfo.SrvDescriptorHeap = mSrvManager->GetDescriptorHeap();
	initInfo.UserData = mSrvManager;

	// SRV確保用関数の設定
	initInfo.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* out_cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE* out_gpu_handle) {
		assert(info && info->UserData);
		SrvManager* srvManager = static_cast<SrvManager*>(info->UserData);
		// SrvManagerからSRVを確保する
		uint32_t index = srvManager->Allocate();
		*out_cpu_handle = srvManager->GetSRVCPUDescriptorHandle(index);
		*out_gpu_handle = srvManager->GetSRVGPUDescriptorHandle(index);
		};

	// SRV解放用関数の設定
	initInfo.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE gpu_handle) {
		assert(info && info->UserData);
		// SrvManagerに個別SRVの解放機能を作っていないため、ここでは何もしない
		(void)info;
		(void)cpu_handle;
		(void)gpu_handle;
		};

	// DirectX12用の初期化を行う
	ImGui_ImplDX12_Init(&initInfo);
#endif
}

// ImGui受付開始関数
void ImGuiManager::Begin() {
#ifdef USE_IMGUI
	// ImGuiフレーム開始
	ImGui_ImplDX12_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
#endif
}

// ImGui受付終了関数
void ImGuiManager::End() {
#ifdef USE_IMGUI
	ImGui::Render();
#endif
}

// 描画関数
void ImGuiManager::Draw() {
#ifdef USE_IMGUI
	ID3D12GraphicsCommandList* commandList = mDxPlatform->GetCommandList();

	// デスクリプタヒープの配列をセットするコマンド
	ID3D12DescriptorHeap* ppHeaps[] = { mSrvManager->GetDescriptorHeap() };
	commandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);
	// 描画コマンドを発行
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);
#endif
}

// 終了処理関数
void ImGuiManager::Finalize() {
#ifdef USE_IMGUI
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
#endif
}
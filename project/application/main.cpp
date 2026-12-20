#include <Windows.h>
#include <cstdint>
#include <format>
#include <string>
#include <fstream>
#include <chrono>
#include <vector>
#include <memory>
#include <numbers>
#include "MathUtils.h"
#include "Audio.h"
#include "Input.h"
#include "WindowsApi.h"
#include "DirectXPlatform.h"
#include "Logger.h"
#include "DebugCamera.h"
#include "D3DResourceLeakChecker.h"
#include "ParticleManager.h"
#include "SpriteManager.h"
#include "SpriteInstance.h"
#include "Material.h"
#include "DirectionalLight.h"
#include "TextureManager.h"
#include "MeshManager.h"
#include "MeshInstance.h"
#include "ModelLibrary.h"
#include "PointLight.h"
#include "SrvManager.h"
#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif
#include "ImGuiManager.h"
#pragma comment(lib, "dxcompiler.lib")

//===============
// main関数
//===============

#pragma region main関数

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	D3DResourceLeakChecker leakCheck;

	//=====================
	// ウィンドウの生成
	//=====================

	// ポインタ
	WindowsApi* windowsApi = nullptr;

	// WindowsApiの初期化
	windowsApi = new WindowsApi();
	windowsApi->Initialize();

	// ポインタ
	DirectXPlatform* dxPlatform = nullptr;

	// DirectXPlatformの初期化
	dxPlatform = new DirectXPlatform();
	dxPlatform->Initialize(windowsApi);

	// SRVマネージャの初期化
	SrvManager* srvManager = nullptr;
	srvManager = SrvManager::GetInstance();
	srvManager->Initialize(dxPlatform);

	// TextureManagerの初期化
	TextureManager::GetInstance()->Initialize(dxPlatform, srvManager);

	MeshManager* meshManager = nullptr;

	// MeshManagerの初期化
	meshManager = new MeshManager();
	meshManager->Initialize(dxPlatform, srvManager);

	// MeshInstanceの初期化
	MeshInstance* meshInstance = new MeshInstance();
	meshInstance->Initialize(meshManager);

	// ModelLibraryの初期化
	ModelLibrary::GetInstance()->Initialize(dxPlatform, srvManager);

	// .objファイルからモデルを読み込む
	ModelLibrary::GetInstance()->LoadModel("plane/plane.obj");
	ModelLibrary::GetInstance()->LoadModel("axis/axis.obj");
	ModelLibrary::GetInstance()->LoadModel("fence/fence.obj");
	ModelLibrary::GetInstance()->LoadModel("terrain/terrain.obj");

	// 初期化済みの3Dオブジェクトにモデルを紐づける
	meshInstance->SetModel("plane/plane.obj");

	// SpriteManagerの初期化
	SpriteManager* spriteManager = nullptr;
	spriteManager = new SpriteManager();
	spriteManager->Initialize(dxPlatform, srvManager);

	// スプライト・3Dモデル用テクスチャの読み込み
	TextureManager::GetInstance()->LoadTexture("resources/plane/uvChecker.png");
	TextureManager::GetInstance()->LoadTexture("resources/plane/circle.png");
	TextureManager::GetInstance()->LoadTexture("resources/sprite/monsterBall.png");
	TextureManager::GetInstance()->LoadTexture("resources/terrain/grass.png");

	// スプライトの初期化
	std::vector<SpriteInstance*> sprites;

	for (uint32_t i = 0; i < 5; ++i) {
		// 1体分のポインタ変数は単数形(sprite)にする
		SpriteInstance* sprite = new SpriteInstance();
		// 偶数番目はuvChecker.png、奇数番目はmonsterBall.pngにする
		std::string texturePath = (i % 2 == 0) ? "resources/plane/uvChecker.png" : "resources/sprite/monsterBall.png";
		sprite->Initialize(spriteManager, texturePath);
		sprite->SetPosition({ 100.0f + i * 200.0f, 100.0f });
		sprite->SetSize({ 150.0f, 150.0f });
		// 配列(sprites)に1体分(sprite)を追加する
		sprites.push_back(sprite);
	}

	//======================================
	// 入力管理クラスのインスタンス生成と初期化
	//======================================

	// Inputクラスのポインタを変数として宣言する
	Input* input = new Input();

	// 作成したインスタンスの初期化関数を呼び出す
	input->Initialize(windowsApi);

	//======================================
	// ImGuiManagerクラスの生成と初期化
	//======================================

	ImGuiManager* imGuiManager = new ImGuiManager();
	imGuiManager->Initialize(windowsApi, dxPlatform, srvManager);

	//==============================
	// 現在時刻でのログファイルの作成
	//==============================

#pragma region 現在時刻でのログファイルの作成

	// 現在時刻を取得(UTC時刻)
	std::chrono::system_clock::time_point now = std::chrono::system_clock::now();

	// ログファイルの名前にコンマ何秒はいらないので、削って秒にする
	std::chrono::time_point<std::chrono::system_clock, std::chrono::seconds>
		nowSeconds = std::chrono::time_point_cast<std::chrono::seconds>(now);

	// 日本時間(PCの設定時間)に変換
	std::chrono::zoned_time localTime{ std::chrono::current_zone(), nowSeconds };

	// formatを使って年月日_時分秒の文字列に変換
	std::string dateString = std::format("{:%Y%m%d_%H%M%S}", localTime);

	// 時刻を使ってファイル名を決定
	std::string logFilePath = std::string("logs/") + dateString + ".log";

	// ファイルを作って書き込み準備
	std::ofstream logStream(logFilePath);

	// ループに入る前に1回出す
	Logger::Log(logStream, "Game Engine Started.");

#pragma endregion

	//===================================
	// オーディオシステムの初期化と読み込み
	//===================================

	Audio* audioManager = Audio::GetInstance();

	// XAudio2の初期化
	audioManager->Initialize();

	//======================
	// 音声データの読み込み
	//======================

	Audio::SoundData soundData1 = audioManager->SoundLoadWave("resources/sound/bgm/Alarm01.wav");

	//=======================
	// デバッグカメラの初期化
	//=======================

#pragma region デバッグカメラの初期化

	// デバッグカメラを使うかどうかのフラグ
	bool useDebugCamera = false;

	// デバッグカメラのインスタンス生成と初期化
	std::unique_ptr<DebugCamera> debugCamera = std::make_unique<DebugCamera>();
	debugCamera->Initialize();

#pragma endregion

	//============================
	// パーティクル関係の初期化
	//============================

#pragma region パーティクル関係の初期化

	// パーティクルマネージャーの生成と初期化(SRVインデックスは自動割り当て)
	std::unique_ptr<ParticleManager> particleManager = std::make_unique<ParticleManager>();
	particleManager->Initialize(dxPlatform, srvManager);

	// Emitterの初期化
	Emitter emitter{};

	// 1回につき3個発生
	emitter.count = 3;

	// 0.5秒ごとに発生
	emitter.frequency = 0.5f;

	// 頻度用時刻の初期化
	emitter.frequencyTime = 0.0f;

	emitter.transform.translate = { 0.0f, 0.0f, 0.0f };
	emitter.transform.rotate = { 0.0f, 0.0f, 0.0f };
	emitter.transform.scale = { 1.0f, 1.0f, 1.0f };

	// DeltaTimeを定義する(ひとまず60fps固定)
	const float kDeltaTime = 1.0f / 60.0f;

#pragma endregion

	//================
	// サウンドの再生
	//================

#pragma region サウンドの再生

	audioManager->SoundPlayWave(soundData1);

#pragma endregion

	//===============================
	// メインループ前で初期化する変数群
	//===============================

#pragma region メインループ前で初期化する変数群

	// カメラのTransform初期値
	Transform cameraTransform{
		{ 1.0f, 1.0f, 1.0f },
		{ 0.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -10.0f }
	};

	// 現在選択中のブレンドモード(3Dモデル・パーティクル用)
	int currentBlendMode = kBlendModeNormal;

	// 現在選択中のブレンドモード(Sprite用)
	int currentSpriteBlendMode = kBlendModeNormal;

	// Spriteブレンドモードの適用方式(0: 全体一括, 1: 1枚ごと個別)
	int spriteBlendApplyMode = 0;

	// 3Dモデルとパーティクルの表示選択フラグ
	bool isDrawModel = true;
	bool isDrawParticles = false;

	// パーティクルのテクスチャ切り替え用の変数
	// 0: uvChecker.png, 1: circle.png
	int currentParticleTextureIndex = 0;

	// ImGuiの切り替え用の変数
	// 0: Plane(uvChecker.png), 1: Plane(circle.png), 2: Axis(axis.obj), 3: Fence(fence.obj), 4: Terrain(terrain.obj)
	int currentModelIndex = 0;

	// 各モデル選択状態ごとのTransform保持用変数
	Transform planeUvCheckerTransform{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
	Transform planeCircleTransform{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
	Transform axisModelTransform{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
	Transform fenceModelTransform{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
	Transform terrainModelTransform{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, -1.0f, 0.0f } };

	// 各モデル選択状態ごとのUVTransform保持用変数
	Transform planeUvCheckerUvTransform{ { -1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
	Transform planeCircleUvTransform{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
	Transform axisModelUvTransform{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
	Transform fenceModelUvTransform{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
	Transform terrainModelUvTransform{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };

	// DirectionalLightの向き変数(正規化でスライダー値が書き換わるのを防ぐため分離する)
	Vector3 lightDirectionInput = { 0.0f, -1.0f, 0.0f };

	// PointLightの減衰パラメータ初期設定
	PointLight* initialPointLightData = meshInstance->GetPointLightData();
	initialPointLightData->radius = 10.0f;
	initialPointLightData->decay = 1.0f;

	// 初期状態のUVTransformをplane.objのマテリアルに反映する
	Matrix4x4 initialUvMatrix = MathUtils::MakeScaleMatrix(planeUvCheckerUvTransform.scale);
	initialUvMatrix = MathUtils::Multiply(initialUvMatrix, MathUtils::MakeRotateZMatrix(planeUvCheckerUvTransform.rotate.z));
	initialUvMatrix = MathUtils::Multiply(initialUvMatrix, MathUtils::MakeTranslateMatrix(planeUvCheckerUvTransform.translate));
	ModelLibrary::GetInstance()->FindModel("plane/plane.obj")->GetMaterialData()->uvTransform = initialUvMatrix;

#pragma endregion

	//=====================
	// メインループ
	//=====================

#pragma region メインループ

	while (true) {

		// Windowsのメッセージ処理
		if (windowsApi->ProcessMessage()) {
			break;
		}

		// 毎フレームのループ内で入力を更新
		input->Update();

#ifdef USE_IMGUI
		// ImGuiの受付開始
		imGuiManager->Begin();
#endif

		//================
		// ゲームの処理
		//================

#pragma region ゲームの処理

		// 各モデルのマテリアルデータとライトデータのポインタを取得する
		Material* planeModelMaterialData = ModelLibrary::GetInstance()->FindModel("plane/plane.obj")->GetMaterialData();
		Material* axisModelMaterialData = ModelLibrary::GetInstance()->FindModel("axis/axis.obj")->GetMaterialData();
		Material* fenceModelMaterialData = ModelLibrary::GetInstance()->FindModel("fence/fence.obj")->GetMaterialData();
		Material* terrainModelMaterialData = ModelLibrary::GetInstance()->FindModel("terrain/terrain.obj")->GetMaterialData();
		DirectionalLight* directionalLightData = meshInstance->GetDirectionalLightData();
		PointLight* pointLightData = meshInstance->GetPointLightData();

		// 選択中のモデルに応じてポインタを切り替える
		Transform* currentTransform = &planeUvCheckerTransform;
		Material* currentMaterialData = planeModelMaterialData;
		Transform* currentUvTransform = &planeUvCheckerUvTransform;

		// switch文での参照ポインタ切替
		switch (currentModelIndex) {
		case 0:
			currentTransform = &planeUvCheckerTransform;
			currentMaterialData = planeModelMaterialData;
			currentUvTransform = &planeUvCheckerUvTransform;
			break;
		case 1:
			currentTransform = &planeCircleTransform;
			currentMaterialData = planeModelMaterialData;
			currentUvTransform = &planeCircleUvTransform;
			break;
		case 2:
			currentTransform = &axisModelTransform;
			currentMaterialData = axisModelMaterialData;
			currentUvTransform = &axisModelUvTransform;
			break;
		case 3:
			currentTransform = &fenceModelTransform;
			currentMaterialData = fenceModelMaterialData;
			currentUvTransform = &fenceModelUvTransform;
			break;
		case 4:
			currentTransform = &terrainModelTransform;
			currentMaterialData = terrainModelMaterialData;
			currentUvTransform = &terrainModelUvTransform;
			break;
		}

		// 選択中のモデル・テクスチャ・Transform・UV行列をmeshInstanceに適用する関数
		auto ApplySelectedModel = [&]() {
			switch (currentModelIndex) {
			case 0:
				meshInstance->SetModel("plane/plane.obj");
				meshInstance->ClearOverrideTexture();
				currentTransform = &planeUvCheckerTransform;
				currentMaterialData = planeModelMaterialData;
				currentUvTransform = &planeUvCheckerUvTransform;
				break;
			case 1:
				meshInstance->SetModel("plane/plane.obj");
				meshInstance->SetTextureFilePath("resources/plane/circle.png");
				currentTransform = &planeCircleTransform;
				currentMaterialData = planeModelMaterialData;
				currentUvTransform = &planeCircleUvTransform;
				break;
			case 2:
				meshInstance->SetModel("axis/axis.obj");
				meshInstance->ClearOverrideTexture();
				currentTransform = &axisModelTransform;
				currentMaterialData = axisModelMaterialData;
				currentUvTransform = &axisModelUvTransform;
				break;
			case 3:
				meshInstance->SetModel("fence/fence.obj");
				meshInstance->ClearOverrideTexture();
				currentTransform = &fenceModelTransform;
				currentMaterialData = fenceModelMaterialData;
				currentUvTransform = &fenceModelUvTransform;
				break;
			case 4:
				meshInstance->SetModel("terrain/terrain.obj");
				meshInstance->ClearOverrideTexture();
				currentTransform = &terrainModelTransform;
				currentMaterialData = terrainModelMaterialData;
				currentUvTransform = &terrainModelUvTransform;
				break;
			}
			meshInstance->SetScale(currentTransform->scale);
			meshInstance->SetRotate(currentTransform->rotate);
			meshInstance->SetTranslate(currentTransform->translate);

			Matrix4x4 uvMatrix = MathUtils::MakeScaleMatrix(currentUvTransform->scale);
			uvMatrix = MathUtils::Multiply(uvMatrix, MathUtils::MakeRotateZMatrix(currentUvTransform->rotate.z));
			uvMatrix = MathUtils::Multiply(uvMatrix, MathUtils::MakeTranslateMatrix(currentUvTransform->translate));
			currentMaterialData->uvTransform = uvMatrix;
			};

		// 開発用UIの処理。実際に開発用のUIを出す場合は、ここをゲーム固有の処理に置き換える
#ifdef USE_IMGUI
		ImGui::Begin("Settings");

		// 各Sprite用のUVTransform保持配列
		static std::vector<Transform> spriteUvTransforms(sprites.size(), { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } });
		if (spriteUvTransforms.size() != sprites.size()) {
			spriteUvTransforms.resize(sprites.size(), { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } });
		}

		// ブレンドモード表示名
		const char* blendModeItems[] = { "None", "Normal", "Add", "Subtract", "Multiply", "Screen" };

		// All Spritesの値を全Spriteの個別設定へコピーしてPer Spriteへ切り替える関数
		auto CopyBlendModeToAllSprites = [&]() {
			BlendMode targetBlendMode = static_cast<BlendMode>(currentSpriteBlendMode);
			for (SpriteInstance* sprite : sprites) {
				sprite->SetBlendMode(targetBlendMode);
			}
			spriteBlendApplyMode = 1;
			};

		// 大まかなタブ分け(System / 3D Model / Sprite)
		if (ImGui::BeginTabBar("SettingsTabs")) {

			//===========================================
			// システム・カメラ・一括リセット
			//===========================================

			if (ImGui::BeginTabItem("System / Camera")) {

				//===========================================
				// ブレンドモード切り替え用UI(Sprite用)
				//===========================================

				ImGui::Separator();
				ImGui::Text("- Sprite Blend Mode Apply Type -");
				ImGui::RadioButton("All Sprites", &spriteBlendApplyMode, 0);
				ImGui::SameLine();
				ImGui::RadioButton("Per Sprite", &spriteBlendApplyMode, 1);

				if (spriteBlendApplyMode == 0) {
					ImGui::Combo("Sprite Blend Mode", &currentSpriteBlendMode, blendModeItems, IM_ARRAYSIZE(blendModeItems));

					// Sprite用ブレンドモードのリセットボタン
					if (ImGui::Button("Reset Sprite Blend Mode")) {
						currentSpriteBlendMode = kBlendModeNormal;
					}

					// 選択中の値を全Spriteの個別設定へコピーしてPer Spriteへ切り替え
					if (ImGui::Button("Copy to All & Per Sprite##System")) {
						CopyBlendModeToAllSprites();
					}
				} else {
					ImGui::Text("Edit each sprite in the 'Sprite' tab.");
				}

				//===========================================
				// カメラ切り替え用UI
				//===========================================

				ImGui::Separator();
				ImGui::Text("- Camera -");
				ImGui::Checkbox("Use Debug Camera", &useDebugCamera);

				// デバッグカメラのリセットボタン
				if (useDebugCamera) {
					if (ImGui::Button("Reset Debug Camera")) {
						debugCamera->Reset();
					}
				}

				// 通常カメラのリセットボタン
				if (ImGui::Button("Reset Normal Camera")) {
					cameraTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, -10.0f } };
				}

				//===========================================
				// すべての設定を一括リセット
				//===========================================

				ImGui::Separator();
				if (ImGui::Button("Reset All Settings")) {

					// ブレンドモードのリセット
					currentBlendMode = kBlendModeNormal;
					currentSpriteBlendMode = kBlendModeNormal;
					spriteBlendApplyMode = 0;

					// 表示選択のリセット
					isDrawModel = true;
					isDrawParticles = false;

					// カメラのリセット
					useDebugCamera = false;
					debugCamera->Reset();
					cameraTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, -10.0f } };

					// モデル選択のリセット
					currentModelIndex = 0;

					// 全モデルのTransformリセット
					planeUvCheckerTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
					planeCircleTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
					axisModelTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
					fenceModelTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
					terrainModelTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, -1.0f, 0.0f } };

					// パーティクル関連のリセット
					currentParticleTextureIndex = 0;
					particleManager->SetTextureFilePath("resources/plane/uvChecker.png");
					*particleManager->GetIsParticlesUpdatePtr() = false;
					*particleManager->GetUseAccelerationFieldPtr() = false;
					*particleManager->GetUseBillboardPtr() = true;
					particleManager->ResetParticles();
					emitter.transform.translate = { 0.0f, 0.0f, 0.0f };
					emitter.frequencyTime = 0.0f;

					// 全モデルのUVTransformリセット
					planeUvCheckerUvTransform = { { -1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
					planeCircleUvTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
					axisModelUvTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
					fenceModelUvTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
					terrainModelUvTransform = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };

					// 全モデルのマテリアルカラー・光沢度・鏡面反射モデルリセット
					planeModelMaterialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
					planeModelMaterialData->uvTransform = MathUtils::MakeIdentity4x4();
					planeModelMaterialData->shininess = 30.0f;
					planeModelMaterialData->specularType = 0;

					axisModelMaterialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
					axisModelMaterialData->uvTransform = MathUtils::MakeIdentity4x4();
					axisModelMaterialData->shininess = 30.0f;
					axisModelMaterialData->specularType = 0;

					fenceModelMaterialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
					fenceModelMaterialData->uvTransform = MathUtils::MakeIdentity4x4();
					fenceModelMaterialData->shininess = 30.0f;
					fenceModelMaterialData->specularType = 0;

					terrainModelMaterialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
					terrainModelMaterialData->uvTransform = MathUtils::MakeIdentity4x4();
					terrainModelMaterialData->shininess = 30.0f;
					terrainModelMaterialData->specularType = 0;

					// ライトのリセット
					lightDirectionInput = { 0.0f, -1.0f, 0.0f };
					directionalLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
					directionalLightData->direction = MathUtils::Normalize({ 0.0f, -1.0f, 0.0f });
					directionalLightData->intensity = 1.0f;

					// PointLightのリセット
					pointLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
					pointLightData->position = { 0.0f, 2.0f, 0.0f };
					pointLightData->intensity = 1.0f;
					pointLightData->radius = 10.0f;
					pointLightData->decay = 1.0f;

					// 初期モデルの状態をmeshInstanceに適用する
					ApplySelectedModel();

					// すべてのSpriteのリセット
					for (size_t i = 0; i < sprites.size(); ++i) {
						sprites[i]->SetSize({ 150.0f, 150.0f });
						sprites[i]->SetRotation(0.0f);
						sprites[i]->SetPosition({ 100.0f + static_cast<float>(i) * 200.0f, 100.0f });
						spriteUvTransforms[i] = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
						sprites[i]->SetUvTransform(MathUtils::MakeIdentity4x4());
						sprites[i]->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
						sprites[i]->SetBlendMode(kBlendModeNormal);
					}
				}
				ImGui::EndTabItem();
			}

			//===========================================
			// 3Dモデル関係
			//===========================================

			if (ImGui::BeginTabItem("3D Model")) {

				// 3Dモデル内のサブタブ分け
				if (ImGui::BeginTabBar("ModelSubTabs")) {

					//-------------------------------------------
					// モデル選択 & SRT
					//-------------------------------------------

					if (ImGui::BeginTabItem("Model & SRT")) {

						//===========================================
						// モデルの表示ON/OFF切り替え
						//===========================================

						ImGui::Separator();
						ImGui::Checkbox("Draw 3D Model", &isDrawModel);

						//===========================================
						// モデルの切り替えラジオボタン
						//===========================================

						ImGui::Separator();
						ImGui::Text("- Select Model -");
						bool isModelChanged = false;
						isModelChanged |= ImGui::RadioButton("Plane (uvChecker.png)", &currentModelIndex, 0);
						isModelChanged |= ImGui::RadioButton("Plane (circle.png)", &currentModelIndex, 1);
						isModelChanged |= ImGui::RadioButton("Axis (axis.obj)", &currentModelIndex, 2);
						isModelChanged |= ImGui::RadioButton("Fence (fence.obj)", &currentModelIndex, 3);
						isModelChanged |= ImGui::RadioButton("Terrain (terrain.obj)", &currentModelIndex, 4);

						// モデル選択のリセットボタン
						if (ImGui::Button("Reset Model Selection")) {
							currentModelIndex = 0;
							isModelChanged = true;
						}

						// currentModelIndex が変更された場合にモデルとポインタを再更新する
						if (isModelChanged) {
							ApplySelectedModel();
						}

						//===========================================
						// モデルのトランスフォーム操作UI
						//===========================================

						ImGui::Separator();
						ImGui::Text("- Model Transform -");

						// 各軸の位置を操作するドラッグUI
						if (ImGui::DragFloat3("Model Position", &currentTransform->translate.x, 0.1f)) {
							meshInstance->SetTranslate(currentTransform->translate);
						}

						// 各軸の回転を操作するスライダー
						if (ImGui::SliderFloat3("Model Rotation", &currentTransform->rotate.x, -std::numbers::pi_v<float>, std::numbers::pi_v<float>)) {
							meshInstance->SetRotate(currentTransform->rotate);
						}

						if (ImGui::DragFloat3("Model Scale", &currentTransform->scale.x, 0.1f)) {
							meshInstance->SetScale(currentTransform->scale);
						}

						// 位置のリセットボタン
						if (ImGui::Button("Reset Position")) {
							currentTransform->translate = (currentModelIndex == 4) ? Vector3{ 0.0f, -1.0f, 0.0f } : Vector3{ 0.0f, 0.0f, 0.0f };
							meshInstance->SetTranslate(currentTransform->translate);
						}

						// 回転のリセットボタン
						if (ImGui::Button("Reset Rotation")) {
							currentTransform->rotate = { 0.0f, 0.0f, 0.0f };
							meshInstance->SetRotate(currentTransform->rotate);
						}

						// スケールのリセットボタン
						if (ImGui::Button("Reset Scale")) {
							currentTransform->scale = { 1.0f, 1.0f, 1.0f };
							meshInstance->SetScale(currentTransform->scale);
						}

						ImGui::EndTabItem();
					}

					//-------------------------------------------
					// UV Transform & 色
					//-------------------------------------------

					if (ImGui::BeginTabItem("UV & Color")) {

						//===========================================
						// モデルのUV座標系を動かせる
						//===========================================

						ImGui::Separator();
						ImGui::Text("- UV Transform -");
						bool isUvChanged = false;
						isUvChanged |= ImGui::DragFloat2("UV Translate", &currentUvTransform->translate.x, 0.01f, -10.0f, 10.0f);
						isUvChanged |= ImGui::DragFloat2("UV Scale", &currentUvTransform->scale.x, 0.01f, -10.0f, 10.0f);
						isUvChanged |= ImGui::SliderAngle("UV Rotate", &currentUvTransform->rotate.z);

						if (isUvChanged) {
							Matrix4x4 uvMatrix = MathUtils::MakeScaleMatrix(currentUvTransform->scale);
							uvMatrix = MathUtils::Multiply(uvMatrix, MathUtils::MakeRotateZMatrix(currentUvTransform->rotate.z));
							uvMatrix = MathUtils::Multiply(uvMatrix, MathUtils::MakeTranslateMatrix(currentUvTransform->translate));
							currentMaterialData->uvTransform = uvMatrix;
						}

						// UVTransformのリセットボタン
						if (ImGui::Button("Reset UV Transform")) {
							if (currentModelIndex == 0) {
								currentUvTransform->scale = { -1.0f, 1.0f, 1.0f };
								currentUvTransform->rotate = { 0.0f, 0.0f, 0.0f };
								currentUvTransform->translate = { 0.0f, 0.0f, 0.0f };
								Matrix4x4 uvMatrix = MathUtils::MakeScaleMatrix(currentUvTransform->scale);
								uvMatrix = MathUtils::Multiply(uvMatrix, MathUtils::MakeRotateZMatrix(currentUvTransform->rotate.z));
								uvMatrix = MathUtils::Multiply(uvMatrix, MathUtils::MakeTranslateMatrix(currentUvTransform->translate));
								currentMaterialData->uvTransform = uvMatrix;
							} else {
								currentUvTransform->scale = { 1.0f, 1.0f, 1.0f };
								currentUvTransform->rotate = { 0.0f, 0.0f, 0.0f };
								currentUvTransform->translate = { 0.0f, 0.0f, 0.0f };
								currentMaterialData->uvTransform = MathUtils::MakeIdentity4x4();
							}
						}

						//===========================================
						// 色編集用のImGui
						//===========================================

						ImGui::Separator();
						ImGui::ColorEdit4("- Color -", &currentMaterialData->color.x);

						// マテリアルカラーのリセットボタン
						if (ImGui::Button("Reset Color")) {
							currentMaterialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
						}

						ImGui::EndTabItem();
					}

					//-------------------------------------------
					// パーティクル
					//-------------------------------------------

					if (ImGui::BeginTabItem("Particles")) {

						ImGui::Separator();

						// パーティクルの表示ON/OFFチェックボックス
						ImGui::Checkbox("Draw Particles", &isDrawParticles);

						// パーティクルのテクスチャ切り替えラジオボタン
						ImGui::Separator();
						ImGui::Text("- Select Particle Texture -");
						bool isParticleTextureChanged = false;
						isParticleTextureChanged |= ImGui::RadioButton("uvChecker.png", &currentParticleTextureIndex, 0);
						isParticleTextureChanged |= ImGui::RadioButton("circle.png", &currentParticleTextureIndex, 1);

						if (isParticleTextureChanged) {
							std::string particleTexturePath = (currentParticleTextureIndex == 0) ? "resources/plane/uvChecker.png" : "resources/plane/circle.png";
							particleManager->SetTextureFilePath(particleTexturePath);
						}

						ImGui::Separator();

						// パーティクル更新のON/OFFチェックボックス
						ImGui::Checkbox("Particles Update", particleManager->GetIsParticlesUpdatePtr());

						// AccelerationField(風)のON/OFFチェックボックス
						ImGui::Checkbox("Use AccelerationField", particleManager->GetUseAccelerationFieldPtr());

						// パーティクル更新フラグのリセットボタン
						if (ImGui::Button("Reset Particles Update")) {
							*particleManager->GetIsParticlesUpdatePtr() = false;
						}

						// 位置をリセットするボタン
						if (ImGui::Button("Reset Particles")) {
							particleManager->ResetParticles();
						}

						// Emitterの位置を操作するドラッグUI
						ImGui::DragFloat3("EmitterTranslate", &emitter.transform.translate.x, 0.01f, -100.0f, 100.0f);

						// Emitterの位置・頻度用時刻をリセットするボタン
						if (ImGui::Button("Reset Emitter")) {
							emitter.transform.translate = { 0.0f, 0.0f, 0.0f };
							emitter.frequencyTime = 0.0f;
						}

						// Particleを3個追加で生成するボタン
						if (ImGui::Button("Add Particles")) {
							particleManager->Emit(emitter);
						}

						// BillboardのON/OFFチェックボックス
						ImGui::Checkbox("useBillboard", particleManager->GetUseBillboardPtr());

						ImGui::EndTabItem();
					}

					//-------------------------------------------
					// ライト
					//-------------------------------------------

					if (ImGui::BeginTabItem("Light")) {

						//===========================================
						// マテリアルの反射設定
						//===========================================

						// 光沢度(shininess)の調整スライダー
						ImGui::DragFloat("Shininess", &currentMaterialData->shininess, 0.5f, 1.0f, 200.0f);

						// 光沢度(shininess)のリセットボタン
						if (ImGui::Button("Reset Shininess")) {
							currentMaterialData->shininess = 30.0f;
						}

						// 鏡面反射モデルの切り替えコンボボックス
						const char* specularTypeItems[] = { "None", "Phong", "Blinn-Phong" };
						ImGui::Combo("Specular Type", &currentMaterialData->specularType, specularTypeItems, IM_ARRAYSIZE(specularTypeItems));

						// 鏡面反射モデルのリセットボタン
						if (ImGui::Button("Reset Specular Type")) {
							currentMaterialData->specularType = 0;
						}

						//===========================================
						// 平行光源(DirectionalLight)の設定
						//===========================================

						ImGui::Separator();
						ImGui::Text("- Directional Light -");

						// ライトの色変更
						ImGui::ColorEdit4("Light Color", &directionalLightData->color.x);

						// ライトの輝度(0.0 ~ 10.0 程度まで動かせるように設定する)
						ImGui::SliderFloat("Intensity", &directionalLightData->intensity, 0.0f, 10.0f);

						// ライトの向き(-10.0 ~ 10.0 の範囲で動かす)
						if (ImGui::SliderFloat3("Light Direction", &lightDirectionInput.x, -10.0f, 10.0f)) {
							// ゼロベクトルでのゼロ除算を防ぎつつ、値が変わったら毎回正規化する
							float lengthSquared = lightDirectionInput.x * lightDirectionInput.x + lightDirectionInput.y * lightDirectionInput.y + lightDirectionInput.z * lightDirectionInput.z;
							if (lengthSquared > 0.000001f) {
								directionalLightData->direction = MathUtils::Normalize(lightDirectionInput);
							}
						}

						// ライト設定全体のリセットボタン
						if (ImGui::Button("Reset Light")) {
							lightDirectionInput = { 0.0f, -1.0f, 0.0f };
							directionalLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
							directionalLightData->direction = MathUtils::Normalize({ 0.0f, -1.0f, 0.0f });
							directionalLightData->intensity = 1.0f;
						}

						//===========================================
						// 点光源(PointLight)の設定
						//===========================================

						ImGui::Separator();
						ImGui::Text("- Point Light -");

						// 点光源の色変更
						ImGui::ColorEdit4("Point Light Color", &pointLightData->color.x);

						// 点光源の位置操作
						ImGui::DragFloat3("Point Light Position", &pointLightData->position.x, 0.1f);

						// 点光源の輝度
						ImGui::SliderFloat("Point Light Intensity", &pointLightData->intensity, 0.0f, 10.0f);

						// 点光源の届く最大距離
						ImGui::DragFloat("Point Light Radius", &pointLightData->radius, 0.1f, 0.01f, 100.0f);

						// 点光源の減衰率
						ImGui::DragFloat("Point Light Decay", &pointLightData->decay, 0.1f, 0.01f, 10.0f);

						// 点光源設定全体のリセットボタン
						if (ImGui::Button("Reset Point Light")) {
							pointLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
							pointLightData->position = { 0.0f, 2.0f, 0.0f };
							pointLightData->intensity = 1.0f;
							pointLightData->radius = 10.0f;
							pointLightData->decay = 1.0f;
						}
						ImGui::EndTabItem();
					}

					//-------------------------------------------
					// Blend Mode
					//-------------------------------------------

					if (ImGui::BeginTabItem("Blend Mode")) {

						ImGui::Separator();
						ImGui::Text("- Blend Mode (3D Model & Particles) -");
						ImGui::Combo("3D Model Blend Mode", &currentBlendMode, blendModeItems, IM_ARRAYSIZE(blendModeItems));

						// 3Dモデル用ブレンドモードのリセットボタン
						if (ImGui::Button("Reset 3D Model Blend Mode")) {
							currentBlendMode = kBlendModeNormal;
						}

						ImGui::EndTabItem();
					}
					ImGui::EndTabBar();
				}
				ImGui::EndTabItem();
			}

			//===========================================
			// Sprite関係
			//===========================================

			if (ImGui::BeginTabItem("Sprite")) {

				//===========================================
				// Spriteのトランスフォーム操作UI
				//===========================================

				ImGui::Separator();
				ImGui::Text("- Sprite Transform -");

				if (!sprites.empty()) {

					// 操作対象のSpriteインデックス
					static int selectedSpriteIndex = 0;
					if (selectedSpriteIndex >= static_cast<int>(sprites.size())) {
						selectedSpriteIndex = 0;
					}
					ImGui::SliderInt("Select Sprite", &selectedSpriteIndex, 0, static_cast<int>(sprites.size()) - 1);

					SpriteInstance* selectedSprite = sprites[selectedSpriteIndex];

					// Sprite内のサブタブ分け
					if (ImGui::BeginTabBar("SpriteSubTabs")) {

						//-------------------------------------------
						// SRT
						//-------------------------------------------

						if (ImGui::BeginTabItem("Transform (SRT)")) {

							// スケール操作
							Vector2 spriteSize = selectedSprite->GetSize();
							if (ImGui::DragFloat2("Sprite Scale", &spriteSize.x, 1.0f)) {
								selectedSprite->SetSize(spriteSize);
							}

							if (ImGui::Button("Reset Sprite Scale")) {
								selectedSprite->SetSize({ 150.0f, 150.0f });
							}

							// 回転操作
							float spriteRotation = selectedSprite->GetRotation();
							if (ImGui::SliderAngle("Sprite Rotation", &spriteRotation)) {
								selectedSprite->SetRotation(spriteRotation);
							}

							if (ImGui::Button("Reset Sprite Rotation")) {
								selectedSprite->SetRotation(0.0f);
							}

							// 座標(平行移動)操作
							Vector2 spritePosition = selectedSprite->GetPosition();
							if (ImGui::DragFloat2("Sprite Position", &spritePosition.x, 1.0f)) {
								selectedSprite->SetPosition(spritePosition);
							}

							if (ImGui::Button("Reset Sprite Position")) {
								selectedSprite->SetPosition({ 100.0f + selectedSpriteIndex * 200.0f, 100.0f });
							}

							ImGui::EndTabItem();
						}

						//-------------------------------------------
						// UV Transform
						//-------------------------------------------

						if (ImGui::BeginTabItem("UV Transform")) {

							// SpriteのUV座標系操作
							ImGui::Separator();
							ImGui::Text("- Sprite UV Transform -");
							Transform& currentSpriteUvTransform = spriteUvTransforms[selectedSpriteIndex];
							bool isSpriteUvChanged = false;
							isSpriteUvChanged |= ImGui::DragFloat2("Sprite UV Translate", &currentSpriteUvTransform.translate.x, 0.01f, -10.0f, 10.0f);
							isSpriteUvChanged |= ImGui::DragFloat2("Sprite UV Scale", &currentSpriteUvTransform.scale.x, 0.01f, -10.0f, 10.0f);
							isSpriteUvChanged |= ImGui::SliderAngle("Sprite UV Rotate", &currentSpriteUvTransform.rotate.z);

							if (isSpriteUvChanged) {
								Matrix4x4 spriteUvMatrix = MathUtils::MakeScaleMatrix(currentSpriteUvTransform.scale);
								spriteUvMatrix = MathUtils::Multiply(spriteUvMatrix, MathUtils::MakeRotateZMatrix(currentSpriteUvTransform.rotate.z));
								spriteUvMatrix = MathUtils::Multiply(spriteUvMatrix, MathUtils::MakeTranslateMatrix(currentSpriteUvTransform.translate));
								selectedSprite->SetUvTransform(spriteUvMatrix);
							}

							// SpriteのUVTransformリセットボタン
							if (ImGui::Button("Reset Sprite UV Transform")) {
								currentSpriteUvTransform.scale = { 1.0f, 1.0f, 1.0f };
								currentSpriteUvTransform.rotate = { 0.0f, 0.0f, 0.0f };
								currentSpriteUvTransform.translate = { 0.0f, 0.0f, 0.0f };
								selectedSprite->SetUvTransform(MathUtils::MakeIdentity4x4());
							}

							ImGui::EndTabItem();
						}

						//-------------------------------------------
						// Color
						//-------------------------------------------

						if (ImGui::BeginTabItem("Color")) {

							// Spriteの色編集用UI
							ImGui::Separator();
							Vector4 spriteColor = selectedSprite->GetColor();
							if (ImGui::ColorEdit4("Sprite Color", &spriteColor.x)) {
								selectedSprite->SetColor(spriteColor);
							}

							// Spriteのカラーリセットボタン
							if (ImGui::Button("Reset Sprite Color")) {
								selectedSprite->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
							}

							ImGui::EndTabItem();
						}

						//-------------------------------------------
						// Blend Mode
						//-------------------------------------------

						if (ImGui::BeginTabItem("Blend Mode")) {

							ImGui::Separator();
							ImGui::Text("- Blend Mode Apply Type -");
							ImGui::RadioButton("All Sprites", &spriteBlendApplyMode, 0);
							ImGui::SameLine();
							ImGui::RadioButton("Per Sprite", &spriteBlendApplyMode, 1);

							if (spriteBlendApplyMode == 0) {
								ImGui::Combo("All Sprites Blend Mode", &currentSpriteBlendMode, blendModeItems, IM_ARRAYSIZE(blendModeItems));

								if (ImGui::Button("Reset All Sprites Blend Mode")) {
									currentSpriteBlendMode = kBlendModeNormal;
								}

								// 選択中の値を全Spriteの個別設定へコピーしてPer Spriteへ切り替え
								if (ImGui::Button("Copy to All & Per Sprite##Sprite")) {
									CopyBlendModeToAllSprites();
								}
							} else {
								int spriteBlendIndex = static_cast<int>(selectedSprite->GetBlendMode());
								if (ImGui::Combo("Selected Sprite Blend Mode", &spriteBlendIndex, blendModeItems, IM_ARRAYSIZE(blendModeItems))) {
									selectedSprite->SetBlendMode(static_cast<BlendMode>(spriteBlendIndex));
								}

								if (ImGui::Button("Reset Selected Sprite Blend Mode")) {
									selectedSprite->SetBlendMode(kBlendModeNormal);
								}
							}
							ImGui::EndTabItem();
						}

						//-------------------------------------------
						// Sprite一括リセット
						//-------------------------------------------

						if (ImGui::BeginTabItem("Sprite Reset")) {

							ImGui::Separator();

							// 選択中のSpriteのSRT・UV・色・ブレンドモードをまとめてリセットする
							if (ImGui::Button("Reset Selected Sprite")) {
								selectedSprite->SetSize({ 150.0f, 150.0f });
								selectedSprite->SetRotation(0.0f);
								selectedSprite->SetPosition({ 100.0f + selectedSpriteIndex * 200.0f, 100.0f });
								spriteUvTransforms[selectedSpriteIndex] = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
								selectedSprite->SetUvTransform(MathUtils::MakeIdentity4x4());
								selectedSprite->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
								selectedSprite->SetBlendMode(kBlendModeNormal);
							}

							// すべてのSpriteのSRT・UV・色・ブレンドモードを初期状態にリセットする
							if (ImGui::Button("Reset All Sprites")) {
								currentSpriteBlendMode = kBlendModeNormal;
								for (size_t i = 0; i < sprites.size(); ++i) {
									sprites[i]->SetSize({ 150.0f, 150.0f });
									sprites[i]->SetRotation(0.0f);
									sprites[i]->SetPosition({ 100.0f + static_cast<float>(i) * 200.0f, 100.0f });
									spriteUvTransforms[i] = { { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
									sprites[i]->SetUvTransform(MathUtils::MakeIdentity4x4());
									sprites[i]->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
									sprites[i]->SetBlendMode(kBlendModeNormal);
								}
							}
							ImGui::EndTabItem();
						}
						ImGui::EndTabBar();
					}
				}
				ImGui::EndTabItem();
			}
			ImGui::EndTabBar();
		}
		ImGui::End();
#endif

		// === デバッグカメラの更新(行列計算の前に呼び出す)=== //
		if (useDebugCamera) {
#ifdef USE_IMGUI
			// キーボードもマウスもImGuiが操作中でない時だけカメラを動かす
			ImGuiIO& imguiIO = ImGui::GetIO();
			if (!imguiIO.WantCaptureKeyboard && !imguiIO.WantCaptureMouse) {
				debugCamera->Update(input);
			}
#else
			debugCamera->Update(input);
#endif
		}

		// === データの計算・定数バッファの更新 === //

		// ビュー行列と射影行列の宣言
		Matrix4x4 viewMatrix;
		Matrix4x4 projectionMatrix;
		Matrix4x4 cameraMatrix;

		if (useDebugCamera) {
			// デバッグカメラの行列を使用
			viewMatrix = debugCamera->GetViewMatrix();
			projectionMatrix = debugCamera->GetProjectionMatrix();
			// ビュー行列の逆行列からカメラ行列を取得
			cameraMatrix = MathUtils::Inverse(viewMatrix);
		} else {
			// 通常カメラの行列を使用
			cameraMatrix = MathUtils::MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
			viewMatrix = MathUtils::Inverse(cameraMatrix);
			projectionMatrix = MathUtils::MakePerspectiveFovMatrix(0.45f, static_cast<float>(WindowsApi::kClientWidth) / static_cast<float>(WindowsApi::kClientHeight), 0.1f, 100.0f);
		}

		// ViewProjectionMatrixの計算
		Matrix4x4 viewProjectionMatrix = MathUtils::Multiply(viewMatrix, projectionMatrix);

		// カメラのワールド座標を取得す
		Vector3 cameraWorldPosition = { cameraMatrix.m[3][0], cameraMatrix.m[3][1], cameraMatrix.m[3][2] };

		// Emitterの自動発生更新処理
		if (particleManager->GetIsParticlesUpdate()) {
			// 時刻を進める
			emitter.frequencyTime += kDeltaTime;
			// 頻度を超えたら発生
			if (emitter.frequency <= emitter.frequencyTime) {
				// 発生処理
				particleManager->Emit(emitter);
				// 余計に過ぎた時間も加味して頻度計算をする
				emitter.frequencyTime -= emitter.frequency;
			}
		}

		// パーティクルの更新処理
		Transform particleBaseTransform{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };
		particleManager->Update(viewProjectionMatrix, cameraMatrix, particleBaseTransform, kDeltaTime);

		// メッシュの更新処理
		meshInstance->Update(viewProjectionMatrix, cameraWorldPosition);

		// Spriteの更新処理
		for (SpriteInstance* sprite : sprites) {
			sprite->Update();
		}

		// ImGuiの受付終了(内部コマンドを生成する)
		imGuiManager->End();

		// 数字の0キーが押された瞬間なら(トリガー処理)
		if (input->IsTriggerKey(DIK_0)) {
			// 出力ウィンドウに「hit 0」と表示
			OutputDebugStringA("hit 0\n");
		}

		// 描画前処理
		dxPlatform->PreDraw();
		srvManager->PreDraw();

		// 3Dオブジェクトの描画
		if (isDrawModel) {

			// 3Dオブジェクトの描画準備(3Dオブジェクトの描画に共通のグラフィックスコマンドを積む)
			meshManager->GeneralDrawingSettings(static_cast<BlendMode>(currentBlendMode));

			// メッシュの描画
			meshInstance->Draw();
		}

		// パーティクルの描画
		if (isDrawParticles) {
			particleManager->Draw(static_cast<BlendMode>(currentBlendMode));
		}

		//==========================================
		// Sprite(2D)の描画設定
		//==========================================

		// Spriteの描画(全体一括 or 1枚ごと個別)
		if (spriteBlendApplyMode == 0) {
			// Spriteの描画準備(Spriteの描画に共通のグラフィックスコマンドを積む)
			spriteManager->GeneralDrawingSettings(static_cast<BlendMode>(currentSpriteBlendMode));

			// Spriteの描画
			for (SpriteInstance* sprite : sprites) {
				sprite->Draw();
			}
		} else {
			// Sprite1枚ごとにブレンドモードを切り替えて描画する
			for (SpriteInstance* sprite : sprites) {
				spriteManager->GeneralDrawingSettings(sprite->GetBlendMode());
				sprite->Draw();
			}
		}

		// 実際のcommandListにImGui描画コマンドを積む
		imGuiManager->Draw();

		// 描画後処理
		dxPlatform->PostDraw();
	}

#pragma endregion

	// 終了時に記録する
	Logger::Log(logStream, "Game Engine Terminated.");

	//===========
	// 解放処理
	//===========

#pragma region 解放処理

	//===========================
	// ImGuiManagerの解放処理
	//===========================

	if (imGuiManager) {
		imGuiManager->Finalize();
		delete imGuiManager;
		imGuiManager = nullptr;
	}

	//===========================
	// 入力管理クラスの解放処理
	//===========================

	if (input) {
		// クラス内部のDirectInputデバイスなどの解放関数を呼ぶ
		input->Finalize();
		// newしたメモリ領域を明示的に削除して解放する
		delete input;
		// 安全のためにポインタをクリアしておく
		input = nullptr;
	}

	// 音声データの解放
	audioManager->SoundUnload(&soundData1);

	// XAudio2の解放処理
	audioManager->Finalize();

	// パーティクルマネージャーとデバッグカメラの解放処理
	particleManager.reset();
	debugCamera.reset();

	// SpriteInstanceの解放処理
	for (SpriteInstance* sprite : sprites) {
		delete sprite;
	}
	sprites.clear();

	// SpriteManagerの解放処理
	delete spriteManager;
	spriteManager = nullptr;

	// TextureManagerの解放処理
	TextureManager::GetInstance()->Finalize();

	// MeshInstanceの解放処理
	delete meshInstance;
	meshInstance = nullptr;

	// MeshManagerの解放処理
	delete meshManager;
	meshManager = nullptr;

	// ModelLibraryの解放処理
	ModelLibrary::GetInstance()->Finalize();

	// DirectXPlatformの終了処理
	dxPlatform->Finalize();

	// SrvManagerの解放処理
	srvManager->Finalize();
	srvManager = nullptr;

	// DirectXPlatformの解放
	delete dxPlatform;
	dxPlatform = nullptr;

	//===========================
	// WindowsApiクラスの解放処理
	//===========================

	// WindowsAPIの終了処理
	windowsApi->Finalize();

	delete windowsApi;
	windowsApi = nullptr;

#pragma endregion

	return 0;
}

#pragma endregion
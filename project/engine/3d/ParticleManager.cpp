#include "ParticleManager.h"
#include "DirectXPlatform.h"
#include "TextureManager.h"
#include "Logger.h"
#include "Easing.h"
#include <numbers>
#include <cassert>
#include <cstring>

// AABBとPointの衝突判定関数
bool ParticleManager::IsCollision(const AABB& aabb, const Vector3& point) {
	return (point.x >= aabb.min.x && point.x <= aabb.max.x &&
			point.y >= aabb.min.y && point.y <= aabb.max.y &&
			point.z >= aabb.min.z && point.z <= aabb.max.z);
}

// パーティクル生成関数
Particle ParticleManager::MakeNewParticle(const Vector3& translate) {

	// 位置と速度を{-1.0f, 1.0f}でランダムに初期化する
	std::uniform_real_distribution<float> randomDistribution(-1.0f, 1.0f);

	// 色をランダムに初期化する
	std::uniform_real_distribution<float> distColor(0.0f, 1.0f);

	// 生存可能な時間を{1.0f, 3.0f}でランダムに初期化する
	std::uniform_real_distribution<float> distLifeTime(1.0f, 3.0f);

	Particle particle;
	particle.transform.scale = { 1.0f, 1.0f, 1.0f };
	particle.transform.rotate = { 0.0f, 0.0f, 0.0f };

	// ランダムなオフセット位置を生成してエミッタの基準位置を加算する
	Vector3 randomTranslate{ randomDistribution(mRandomEngine), randomDistribution(mRandomEngine), randomDistribution(mRandomEngine) };
	particle.transform.translate = translate + randomTranslate;

	particle.velocity = { randomDistribution(mRandomEngine), randomDistribution(mRandomEngine), randomDistribution(mRandomEngine) };
	particle.color = { distColor(mRandomEngine), distColor(mRandomEngine), distColor(mRandomEngine), 1.0f };
	particle.lifeTime = distLifeTime(mRandomEngine);
	particle.currentTime = 0.0f;

	return particle;
}

// Emitterでパーティクルを生成し、spliceで結合する関数
void ParticleManager::Emit(const Emitter& emitter) {

	std::list<Particle> newParticles;

	for (uint32_t count = 0; count < emitter.count; ++count) {
		newParticles.push_back(MakeNewParticle(emitter.transform.translate));
	}

	// splice関数で生成したリストを末尾に一括連結
	mParticles.splice(mParticles.end(), newParticles);
}

// 初期化関数
void ParticleManager::Initialize(DirectXPlatform* dxPlatform, uint32_t descriptorIndex) {

	// DirectXPlatformを記録
	mDxPlatform = dxPlatform;

	// SRVインデックスが0の場合はDirectXPlatformから自動採番する
	uint32_t srvIndex = (descriptorIndex == 0) ? dxPlatform->AllocateSrvIndex() : descriptorIndex;

	// ルートシグネチャとグラフィックスパイプラインの生成
	CreateRootSignature();
	CreateGraphicsPipelineState();

	// 板ポリゴン頂点データとマテリアルデータの作成
	CreateVertexData();
	CreateMaterialData();

	// パーティクル用テクスチャの読み込みとインデックス取得(初期状態はuvChecker.pngにする)
	TextureManager::GetInstance()->LoadTexture("resources/plane/uvChecker.png");
	TextureManager::GetInstance()->LoadTexture("resources/plane/circle.png");
	mTextureIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath("resources/plane/uvChecker.png");

	// 乱数生成器の初期化
	std::random_device seedGenerator;
	mRandomEngine.seed(seedGenerator());

	// AccelerationFieldの初期設定(+x方向に 15m/s^2 の加速度、範囲は原点中心に -1m ~ 1m)
	mAccelerationField.acceleration = { 15.0f, 0.0f, 0.0f };
	mAccelerationField.area.min = { -1.0f, -1.0f, -1.0f };
	mAccelerationField.area.max = { 1.0f, 1.0f, 1.0f };

	// インスタンスのTransformMatrixリソースを作る
	mInstancingResource = dxPlatform->CreateBufferResource(sizeof(ParticleForGPU) * kNumMaxInstance);

	// 書き込むためのアドレスを取得
	mInstancingResource.Get()->Map(0, nullptr, reinterpret_cast<void**>(&mInstancingData));

	// 単位行列を書き込む
	for (uint32_t index = 0; index < kNumMaxInstance; ++index) {
		mInstancingData[index].wvp = MathUtils::MakeIdentity4x4();
		mInstancingData[index].world = MathUtils::MakeIdentity4x4();
		mInstancingData[index].worldInverseTranspose = MathUtils::MakeIdentity4x4();
		mInstancingData[index].color = { 1.0f, 1.0f, 1.0f, 1.0f };
	}

	//==================================================
	// Instancing用のTransformMatrixResourceのSRVを作成
	//==================================================

	D3D12_SHADER_RESOURCE_VIEW_DESC instancingSrvDesc{};
	instancingSrvDesc.Format = DXGI_FORMAT_UNKNOWN;
	instancingSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	instancingSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
	instancingSrvDesc.Buffer.FirstElement = 0;
	instancingSrvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
	instancingSrvDesc.Buffer.NumElements = kNumMaxInstance;
	instancingSrvDesc.Buffer.StructureByteStride = sizeof(ParticleForGPU);

	D3D12_CPU_DESCRIPTOR_HANDLE instancingSrvHandleCPU = dxPlatform->GetSRVCPUDescriptorHandle(srvIndex);
	mInstancingSrvHandleGPU = dxPlatform->GetSRVGPUDescriptorHandle(srvIndex);

	// SRVを作成
	dxPlatform->GetDevice()->CreateShaderResourceView(mInstancingResource.Get(), &instancingSrvDesc, instancingSrvHandleCPU);

	// Instancing用に最大数分のTransformを用意し、それぞれ位置が少しずつずれるように初期化する
	for (uint32_t index = 0; index < kNumMaxInstance; ++index) {
		mParticles.push_back(MakeNewParticle());
	}
}

// 位置をリセットする関数
void ParticleManager::ResetParticles() {
	mParticles.clear();
	for (uint32_t index = 0; index < kNumMaxInstance; ++index) {
		mParticles.push_back(MakeNewParticle());
	}
}

// 更新関数
void ParticleManager::Update(const Matrix4x4& viewProjectionMatrix, const Matrix4x4& cameraMatrix, const Transform& currentTransform, float kDeltaTime) {

	// 描画すべきインスタンス数
	mNumInstance = 0;

	// ビルボード行列の計算
	Matrix4x4 billboardMatrix = MathUtils::MakeIdentity4x4();

	if (mUseBillboard) {

		// 裏が見えているのでくるっと反対側に回す回転行列を作成する
		Matrix4x4 backToFrontMatrix = MathUtils::MakeRotateYMatrix(std::numbers::pi_v<float>);

		// BillboardMatrixの計算
		billboardMatrix = MathUtils::Multiply(backToFrontMatrix, cameraMatrix);

		// 平行移動成分はいらない
		billboardMatrix.m[3][0] = 0.0f;
		billboardMatrix.m[3][1] = 0.0f;
		billboardMatrix.m[3][2] = 0.0f;
	}

	// WVP等を計算して、Resourceに書き込む
	for (std::list<Particle>::iterator particleIterator = mParticles.begin(); particleIterator != mParticles.end(); ) {

		// 生存時間を過ぎていたら更新せず、描画対象にしない(生存期間が過ぎたParticleはlistから消す。戻り値が次のイテレータとなる)
		if (particleIterator->lifeTime <= particleIterator->currentTime) {
			particleIterator = mParticles.erase(particleIterator);
			continue;
		}

		// isParticlesUpdateがtrueの時のみ移動と時間経過を行う
		if (mIsParticlesUpdate) {

			// AccelerationFieldがONの場合、範囲内のParticleに加速度を適用する
			if (mUseAccelerationField) {
				if (IsCollision(mAccelerationField.area, particleIterator->transform.translate)) {
					particleIterator->velocity += mAccelerationField.acceleration * kDeltaTime;
				}
			}

			// 速度を適用
			particleIterator->transform.translate += particleIterator->velocity * kDeltaTime;

			// 経過時間を加算する
			particleIterator->currentTime += kDeltaTime;
		}

		// GPUのリソース上限数(kNumMaxInstance)を超えて書き込まないようにバッファオーバーラン対策
		if (mNumInstance < kNumMaxInstance) {

			// 操作用Transform(currentTransform)と各インスタンスのTransformを合成する
			Vector3 scale = { particleIterator->transform.scale.x * currentTransform.scale.x, particleIterator->transform.scale.y * currentTransform.scale.y, particleIterator->transform.scale.z * currentTransform.scale.z };
			Vector3 rotate = { particleIterator->transform.rotate.x + currentTransform.rotate.x, particleIterator->transform.rotate.y + currentTransform.rotate.y, particleIterator->transform.rotate.z + currentTransform.rotate.z };
			Vector3 translate = { particleIterator->transform.translate.x + currentTransform.translate.x, particleIterator->transform.translate.y + currentTransform.translate.y, particleIterator->transform.translate.z + currentTransform.translate.z };

			// ワールド行列の計算(useBillboardがtrueの場合は scaleMatrix * billboardMatrix * translateMatrix で計算する)
			Matrix4x4 worldMatrix;

			if (mUseBillboard) {
				Matrix4x4 scaleMatrix = MathUtils::MakeScaleMatrix(scale);
				Matrix4x4 translateMatrix = MathUtils::MakeTranslateMatrix(translate);
				worldMatrix = MathUtils::Multiply(scaleMatrix, MathUtils::Multiply(billboardMatrix, translateMatrix));
			} else {
				worldMatrix = MathUtils::MakeAffineMatrix(scale, rotate, translate);
			}

			Matrix4x4 worldViewProjectionMatrix = MathUtils::Multiply(worldMatrix, viewProjectionMatrix);

			mInstancingData[mNumInstance].wvp = worldViewProjectionMatrix;
			mInstancingData[mNumInstance].world = worldMatrix;
			mInstancingData[mNumInstance].worldInverseTranspose = MathUtils::Transpose(MathUtils::Inverse(worldMatrix));
			mInstancingData[mNumInstance].color = particleIterator->color;

			// 経過時間の進行度割合(0.0f ~ 1.0f)を計算
			float t = particleIterator->currentTime / particleIterator->lifeTime;

			// 徐々に透明化させるためにイージングを適用する
			// EaseInQuartの場合、消え際に向かって急速に透明化していく
			float alpha = 1.0f - Easing::EaseInQuart(t);

			// 算出したアルファ値をinstancingDataに書き込む
			mInstancingData[mNumInstance].color.w = alpha;

			// 生きているパーティクルの数を1つカウントする
			++mNumInstance;
		}
		// 次のパーティクルに進める
		++particleIterator;
	}
}

// 描画関数
void ParticleManager::Draw(BlendMode blendMode) {

	// 描画するインスタンスがなければ何もしない
	if (mNumInstance == 0) {
		return;
	}

	// 範囲外アクセス防止
	size_t blendIndex = static_cast<size_t>(blendMode);
	assert(blendIndex < kCountOfBlendMode);

	// コマンドリストの取得
	ID3D12GraphicsCommandList* commandList = mDxPlatform->GetCommandList();

	// ルートシグネチャとパイプラインステートを設定
	commandList->SetGraphicsRootSignature(mRootSignature.Get());
	commandList->SetPipelineState(mGraphicsPipelineStates[blendIndex].Get());

	// プリミティブトポロジーと頂点バッファビューを設定
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->IASetVertexBuffers(0, 1, &mVertexBufferView);

	// マテリアル用のCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(0, mMaterialResource->GetGPUVirtualAddress());

	// Instancing用のStructuredBufferのSRVを設定
	commandList->SetGraphicsRootDescriptorTable(1, mInstancingSrvHandleGPU);

	// テクスチャのSRVを設定
	commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(mTextureIndex));

	// インスタンシング描画
	commandList->DrawInstanced(6, mNumInstance, 0, 0);
}

// ルートシグネチャの作成関数
void ParticleManager::CreateRootSignature() {

	D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature{};
	descriptionRootSignature.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	// DescriptorRangeの設定(テクスチャ用: t0)
	D3D12_DESCRIPTOR_RANGE descriptorRange[1] = {};
	descriptorRange[0].BaseShaderRegister = 0;
	descriptorRange[0].NumDescriptors = 1;
	descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	// DescriptorRangeの設定(Instancing用: t0)
	D3D12_DESCRIPTOR_RANGE descriptorRangeForInstancing[1] = {};
	descriptorRangeForInstancing[0].BaseShaderRegister = 0;
	descriptorRangeForInstancing[0].NumDescriptors = 1;
	descriptorRangeForInstancing[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	descriptorRangeForInstancing[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	// RootParameterの生成
	D3D12_ROOT_PARAMETER rootParameters[3] = {};

	// 0: PixelShaderのMaterial(b0)
	rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[0].Descriptor.ShaderRegister = 0;

	// 1: VertexShaderのStructuredBuffer(t0)
	rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	rootParameters[1].DescriptorTable.pDescriptorRanges = descriptorRangeForInstancing;
	rootParameters[1].DescriptorTable.NumDescriptorRanges = _countof(descriptorRangeForInstancing);

	// 2: PixelShaderのTexture(t0)
	rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[2].DescriptorTable.pDescriptorRanges = descriptorRange;
	rootParameters[2].DescriptorTable.NumDescriptorRanges = _countof(descriptorRange);

	descriptionRootSignature.pParameters = rootParameters;
	descriptionRootSignature.NumParameters = _countof(rootParameters);

	// Samplerの設定
	D3D12_STATIC_SAMPLER_DESC staticSamplers[1] = {};
	staticSamplers[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
	staticSamplers[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
	staticSamplers[0].MaxLOD = D3D12_FLOAT32_MAX;
	staticSamplers[0].ShaderRegister = 0;
	staticSamplers[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	descriptionRootSignature.pStaticSamplers = staticSamplers;
	descriptionRootSignature.NumStaticSamplers = _countof(staticSamplers);

	Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob = nullptr;
	Microsoft::WRL::ComPtr<ID3DBlob> errorBlob = nullptr;
	HRESULT hr = D3D12SerializeRootSignature(&descriptionRootSignature, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);

	if (FAILED(hr)) {
		if (errorBlob) {
			Logger::Log(reinterpret_cast<char*>(errorBlob->GetBufferPointer()));
			assert(false);
		}
	}

	hr = mDxPlatform->GetDevice()->CreateRootSignature(0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(), IID_PPV_ARGS(&mRootSignature));
	assert(SUCCEEDED(hr));
}

// グラフィックスパイプラインの生成関数
void ParticleManager::CreateGraphicsPipelineState() {

	// InputLayoutの設定
	D3D12_INPUT_ELEMENT_DESC inputElementDescs[3] = {};
	inputElementDescs[0].SemanticName = "POSITION";
	inputElementDescs[0].SemanticIndex = 0;
	inputElementDescs[0].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	inputElementDescs[0].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;
	inputElementDescs[1].SemanticName = "TEXCOORD";
	inputElementDescs[1].SemanticIndex = 0;
	inputElementDescs[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	inputElementDescs[1].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;
	inputElementDescs[2].SemanticName = "NORMAL";
	inputElementDescs[2].SemanticIndex = 0;
	inputElementDescs[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	inputElementDescs[2].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc{};
	inputLayoutDesc.pInputElementDescs = inputElementDescs;
	inputLayoutDesc.NumElements = _countof(inputElementDescs);

	// BlendStateの設定
	D3D12_BLEND_DESC noneBlendDesc{};
	noneBlendDesc.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

	D3D12_BLEND_DESC normalBlendDesc{};
	normalBlendDesc.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
	normalBlendDesc.RenderTarget[0].BlendEnable = true;
	normalBlendDesc.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
	normalBlendDesc.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
	normalBlendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
	normalBlendDesc.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
	normalBlendDesc.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
	normalBlendDesc.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;

	D3D12_BLEND_DESC addBlendDesc = normalBlendDesc;
	addBlendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_ONE;

	D3D12_BLEND_DESC subtractBlendDesc = normalBlendDesc;
	subtractBlendDesc.RenderTarget[0].BlendOp = D3D12_BLEND_OP_REV_SUBTRACT;
	subtractBlendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_ONE;

	D3D12_BLEND_DESC multiplyBlendDesc = normalBlendDesc;
	multiplyBlendDesc.RenderTarget[0].SrcBlend = D3D12_BLEND_ZERO;
	multiplyBlendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_SRC_COLOR;

	D3D12_BLEND_DESC screenBlendDesc = normalBlendDesc;
	screenBlendDesc.RenderTarget[0].SrcBlend = D3D12_BLEND_INV_DEST_COLOR;
	screenBlendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_ONE;

	D3D12_BLEND_DESC blendDescs[kCountOfBlendMode] = {
		noneBlendDesc,
		normalBlendDesc,
		addBlendDesc,
		subtractBlendDesc,
		multiplyBlendDesc,
		screenBlendDesc
	};

	// RasterizerStateの設定(裏面も表示する)
	D3D12_RASTERIZER_DESC rasterizerDesc{};
	rasterizerDesc.CullMode = D3D12_CULL_MODE_NONE;
	rasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;

	// シェーダーのコンパイル
	Microsoft::WRL::ComPtr<IDxcBlob> vertexShaderBlob = mDxPlatform->CompileShader(L"resources/shaders/Particle.VS.hlsl", L"vs_6_0");
	assert(vertexShaderBlob != nullptr);

	Microsoft::WRL::ComPtr<IDxcBlob> pixelShaderBlob = mDxPlatform->CompileShader(L"resources/shaders/Particle.PS.hlsl", L"ps_6_0");
	assert(pixelShaderBlob != nullptr);

	// DepthStencilStateの設定(深度テストは有効・深度書き込みは無効にして透明同士の重なりを防ぐ)
	D3D12_DEPTH_STENCIL_DESC depthStencilDesc{};
	depthStencilDesc.DepthEnable = true;
	depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
	depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;

	// PSOの生成
	D3D12_GRAPHICS_PIPELINE_STATE_DESC graphicsPipelineStateDesc{};
	graphicsPipelineStateDesc.pRootSignature = mRootSignature.Get();
	graphicsPipelineStateDesc.InputLayout = inputLayoutDesc;
	graphicsPipelineStateDesc.VS = { vertexShaderBlob->GetBufferPointer(), vertexShaderBlob->GetBufferSize() };
	graphicsPipelineStateDesc.PS = { pixelShaderBlob->GetBufferPointer(), pixelShaderBlob->GetBufferSize() };
	graphicsPipelineStateDesc.RasterizerState = rasterizerDesc;
	graphicsPipelineStateDesc.DepthStencilState = depthStencilDesc;
	graphicsPipelineStateDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
	graphicsPipelineStateDesc.NumRenderTargets = 1;
	graphicsPipelineStateDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	graphicsPipelineStateDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	graphicsPipelineStateDesc.SampleDesc.Count = 1;
	graphicsPipelineStateDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

	for (size_t i = 0; i < kCountOfBlendMode; ++i) {
		graphicsPipelineStateDesc.BlendState = blendDescs[i];
		HRESULT hr = mDxPlatform->GetDevice()->CreateGraphicsPipelineState(&graphicsPipelineStateDesc, IID_PPV_ARGS(&mGraphicsPipelineStates[i]));
		assert(SUCCEEDED(hr));
	}
}

// 板ポリゴン頂点データの作成関数
void ParticleManager::CreateVertexData() {

	VertexData vertices[6] = {
		{ { -0.5f,  0.5f, 0.0f, 1.0f },{ 0.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } },
		{ { 0.5f,  0.5f, 0.0f, 1.0f },{ 1.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } },
		{ { -0.5f, -0.5f, 0.0f, 1.0f },{ 0.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } },
		{ { -0.5f, -0.5f, 0.0f, 1.0f },{ 0.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } },
		{ { 0.5f,  0.5f, 0.0f, 1.0f },{ 1.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } },
		{ { 0.5f, -0.5f, 0.0f, 1.0f },{ 1.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } },
	};

	UINT sizeInBytes = sizeof(vertices);
	mVertexResource = mDxPlatform->CreateBufferResource(sizeInBytes);

	mVertexBufferView.BufferLocation = mVertexResource->GetGPUVirtualAddress();
	mVertexBufferView.SizeInBytes = sizeInBytes;
	mVertexBufferView.StrideInBytes = sizeof(VertexData);

	VertexData* vertexData = nullptr;
	mVertexResource->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));
	std::memcpy(vertexData, vertices, sizeInBytes);
}

// マテリアルデータの作成関数
void ParticleManager::CreateMaterialData() {

	mMaterialResource = mDxPlatform->CreateBufferResource(sizeof(Material));
	mMaterialResource->Map(0, nullptr, reinterpret_cast<void**>(&mMaterialData));

	mMaterialData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	mMaterialData->enableLighting = false;
	mMaterialData->uvTransform = MathUtils::MakeIdentity4x4();
	mMaterialData->shininess = 30.0f;
	mMaterialData->specularType = 0;
}
#pragma once
#include "VertexData.h"
#include "MaterialData.h"

// モデルデータ
struct ModelData {
	// 頂点配列
	std::vector<VertexData> vertices;
	// マテリアルデータ
	MaterialData material;
};
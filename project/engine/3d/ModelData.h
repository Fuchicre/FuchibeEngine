#pragma once
#include "VertexData.h"
#include "MaterialData.h"

// モデルデータ
struct ModelData {
	std::vector<VertexData> vertices;
	MaterialData material;
};
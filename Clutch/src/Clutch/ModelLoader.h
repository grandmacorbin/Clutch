#pragma once
#include "Clutch/Core.h"
#include "Clutch/Vertex.h"

namespace Clutch {

	struct MeshData {
		std::vector<Vertex> vertices;
		std::vector<uint32_t> indices;
	};

	namespace ModelLoader {

		CLUTCH_API MeshData Load(const std::string& filePath);

	}

}



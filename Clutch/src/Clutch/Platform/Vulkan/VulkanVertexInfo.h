#pragma once
#include "Volk/volk.h"
#include "Clutch/Vertex.h"

namespace Clutch {
	namespace VulkanVertexInfo {
		VkVertexInputBindingDescription getBindingDescrption();
		std::array<VkVertexInputAttributeDescription, 2> getAttributeDescriptions();
	}
		

}
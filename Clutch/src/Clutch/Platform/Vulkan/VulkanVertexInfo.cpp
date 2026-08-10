#include "ctpch.h"
#include "VulkanVertexInfo.h"

namespace Clutch {
	namespace VulkanVertexInfo {
		VkVertexInputBindingDescription getBindingDescrption()
		{
			return { .binding = 0, .stride = sizeof(Vertex), .inputRate = VK_VERTEX_INPUT_RATE_VERTEX };
		}

		std::array<VkVertexInputAttributeDescription, 2> getAttributeDescriptions()
		{
			return { {
					{.location = 0, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(Vertex, position) },
					{.location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(Vertex, color) }
				} };
		}

	}
	
}
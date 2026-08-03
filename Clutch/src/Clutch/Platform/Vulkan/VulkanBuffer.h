#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "glm/glm.hpp"
#include "Clutch/Platform/Vulkan/VulkanContext.h"

namespace Clutch {

	class CLUTCH_API VulkanBuffer
	{
	public:
		struct Vertex
		{
			glm::vec2 position;
			glm::vec3 color;

			static VkVertexInputBindingDescription getBindingDescrption()
			{
				return { .binding = 0, .stride = sizeof(Vertex), .inputRate = VK_VERTEX_INPUT_RATE_VERTEX };
			}

			static std::array<VkVertexInputAttributeDescription, 2> getAttributeDescriptions()
			{
				return {{{.location = 0, .binding = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(Vertex, position) },
						{.location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(Vertex, color)}} };
			}
		};
		const std::vector<Vertex> vertices = {
			{{-0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}},
			{{0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}},
			{{0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}},
			{{-0.5f, 0.5f}, {1.0f, 1.0f, 1.0f}}
		};
		const std::vector<uint16_t> indices = {
			0, 1, 2, 2, 3, 0
		};

		VulkanBuffer(VulkanContext* context) : m_VulkanContext(context)
		{
		}

		~VulkanBuffer()
		{
			destroy();
		}

		void Init();

		void destroy();

		VkBuffer getVertexBuffer() const { return m_VertexBuffer; }

		VkBuffer getIndexBuffer() const { return m_IndexBuffer; }

		const std::vector<Vertex> getVertices() const { return vertices; }

		const std::vector<uint16_t> getIndices() const{ return indices; }

	private:
		bool createVertexBuffer();
		bool createIndexBuffer();
		uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
		std::pair<VkBuffer, VkDeviceMemory> createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties);
		bool copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);
		bool createCommandPool();


		VulkanContext* m_VulkanContext;

		VkBuffer m_VertexBuffer;
		VkDeviceMemory m_VertexBufferMemory;
		VkBuffer m_IndexBuffer;
		VkDeviceMemory m_IndexBufferMemory;
		VkCommandPool m_CommandPool;



	};

}



#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "glm/glm.hpp"
#include "Clutch/Vertex.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanMemoryUtils.h"

namespace Clutch {

	class CLUTCH_API VulkanBuffer
	{
	public:
		VulkanBuffer(VulkanContext* context, std::vector<Vertex> vertices, std::vector<uint32_t> indices)
			: m_VulkanContext(context), m_Vertices(vertices), m_Indices(indices)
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

		const std::vector<Vertex>& getVertices() const { return m_Vertices; }

		const uint32_t getVertexCount() const { return static_cast<uint32_t>(m_Vertices.size()); }

		const std::vector<uint32_t>& getIndices() const { return m_Indices; }

		const uint32_t getIndexCount() const { return static_cast<uint32_t>(m_Indices.size()); }

	private:
		bool createVertexBuffer();
		bool createIndexBuffer();
		bool createCommandPool();

		VulkanContext* m_VulkanContext;
		VkBuffer m_VertexBuffer;
		VkDeviceMemory m_VertexBufferMemory;
		VkBuffer m_IndexBuffer;
		VkDeviceMemory m_IndexBufferMemory;
		VkCommandPool m_CommandPool;
		std::vector<Vertex> m_Vertices;
		std::vector<uint32_t> m_Indices;



	};

}



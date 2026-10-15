#include "ctpch.h"
#include "VulkanBuffer.h"


namespace Clutch {
	
	void VulkanBuffer::Init()
	{
		if(!createCommandPool())
		{
			CT_ERROR("Failed to create Command Pool");
			return;
		}

		if (!createVertexBuffer())
		{
			CT_ERROR("Failed to create Vertex Buffer");
			return;
		}

		if (!createIndexBuffer())
		{
			CT_ERROR("Failed to create Index Buffer");
			return;
		}
	}

	void VulkanBuffer::destroy()
	{
		if(m_CommandPool != VK_NULL_HANDLE)
		{
			vkDestroyCommandPool(m_VulkanContext->getDevice(), m_CommandPool, nullptr);
			m_CommandPool = VK_NULL_HANDLE;
		}

		if(m_VertexBufferMemory != VK_NULL_HANDLE)
		{
			vkFreeMemory(m_VulkanContext->getDevice(), m_VertexBufferMemory, nullptr);
			m_VertexBufferMemory = VK_NULL_HANDLE;
		}

		if(m_VertexBuffer != VK_NULL_HANDLE)
		{
			vkDestroyBuffer(m_VulkanContext->getDevice(), m_VertexBuffer, nullptr);
			m_VertexBuffer = VK_NULL_HANDLE;
		}

		if (m_IndexBufferMemory != VK_NULL_HANDLE)
		{
			vkFreeMemory(m_VulkanContext->getDevice(), m_IndexBufferMemory, nullptr);
			m_IndexBufferMemory = VK_NULL_HANDLE;
		}

		if (m_IndexBuffer != VK_NULL_HANDLE)
		{
			vkDestroyBuffer(m_VulkanContext->getDevice(), m_IndexBuffer, nullptr);
			m_IndexBuffer = VK_NULL_HANDLE;
		}
	}

	bool VulkanBuffer::createVertexBuffer()
	{
		VkDeviceSize bufferSize = sizeof(m_Vertices[0]) * m_Vertices.size();

		auto [stagingBuffer, stagingBufferMemory] = 
			VulkanMemoryUtils::createBuffer(m_VulkanContext, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
		if (stagingBuffer == VK_NULL_HANDLE || stagingBufferMemory == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create vertex staging buffer");
			return false; 
		}

		void* dataStaging;
		vkMapMemory(m_VulkanContext->getDevice(), stagingBufferMemory, 0, bufferSize, 0, &dataStaging);
		memcpy(dataStaging, m_Vertices.data(), bufferSize);
		vkUnmapMemory(m_VulkanContext->getDevice(), stagingBufferMemory);

		std::tie(m_VertexBuffer, m_VertexBufferMemory) = 
			VulkanMemoryUtils::createBuffer(m_VulkanContext, bufferSize,
				VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if (m_VertexBuffer == VK_NULL_HANDLE || m_VertexBufferMemory == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create buffer");
			return false;
		}


		if (!VulkanMemoryUtils::copyBuffer(m_VulkanContext, m_CommandPool, stagingBuffer, m_VertexBuffer, bufferSize))
		{
			CT_ERROR("Failed to copy vertex buffer");
			return false;
		}

		vkDestroyBuffer(m_VulkanContext->getDevice(), stagingBuffer, nullptr);
		vkFreeMemory(m_VulkanContext->getDevice(), stagingBufferMemory, nullptr);

		return true;
	}

	bool VulkanBuffer::createIndexBuffer()
	{
		VkDeviceSize bufferSize = sizeof(m_Indices[0]) * m_Indices.size();

		auto [stagingBuffer, stagingBufferMemory] = 
			VulkanMemoryUtils::createBuffer(m_VulkanContext, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
		if (stagingBuffer == VK_NULL_HANDLE || stagingBufferMemory == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create index staging buffer");
			return false;
		}

		void* dataStaging;
		vkMapMemory(m_VulkanContext->getDevice(), stagingBufferMemory, 0, bufferSize, 0, &dataStaging);
		memcpy(dataStaging, m_Indices.data(), bufferSize);
		vkUnmapMemory(m_VulkanContext->getDevice(), stagingBufferMemory);

		std::tie(m_IndexBuffer, m_IndexBufferMemory) =
			VulkanMemoryUtils::createBuffer(m_VulkanContext, bufferSize,
				VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if (m_IndexBuffer == VK_NULL_HANDLE || m_IndexBufferMemory == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create Index buffer");
			return false;
		}

		if (!VulkanMemoryUtils::copyBuffer(m_VulkanContext, m_CommandPool, stagingBuffer, m_IndexBuffer, bufferSize))
		{
			CT_ERROR("Failed to copy index buffer");
			return false;
		}
		vkDestroyBuffer(m_VulkanContext->getDevice(), stagingBuffer, nullptr);
		vkFreeMemory(m_VulkanContext->getDevice(), stagingBufferMemory, nullptr);

		return true;
	}
	
	bool VulkanBuffer::createCommandPool()
	{
		VkCommandPoolCreateInfo poolInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
			.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
			.queueFamilyIndex = m_VulkanContext->getGraphicsIndex(),
		};

		if (vkCreateCommandPool(m_VulkanContext->getDevice(), &poolInfo, nullptr, &m_CommandPool) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create Command Pool");
			return false;
		}

		return true;
	}

}
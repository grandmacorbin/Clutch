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
		VkDeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();

		auto [stagingBuffer, stagingBufferMemory] = 
			createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
		if (stagingBuffer == VK_NULL_HANDLE || stagingBufferMemory == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create vertex staging buffer");
			return false; 
		}

		void* dataStaging;
		vkMapMemory(m_VulkanContext->getDevice(), stagingBufferMemory, 0, bufferSize, 0, &dataStaging);
		memcpy(dataStaging, vertices.data(), bufferSize);
		vkUnmapMemory(m_VulkanContext->getDevice(), stagingBufferMemory);

		std::tie(m_VertexBuffer, m_VertexBufferMemory) = 
			createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if (m_VertexBuffer == VK_NULL_HANDLE || m_VertexBufferMemory == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create buffer");
			return false;
		}


		if (!copyBuffer(stagingBuffer, m_VertexBuffer, bufferSize))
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
		VkDeviceSize bufferSize = sizeof(indices[0]) * indices.size();

		auto [stagingBuffer, stagingBufferMemory] = 
			createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
		if (stagingBuffer == VK_NULL_HANDLE || stagingBufferMemory == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create index staging buffer");
			return false;
		}

		void* dataStaging;
		vkMapMemory(m_VulkanContext->getDevice(), stagingBufferMemory, 0, bufferSize, 0, &dataStaging);
		memcpy(dataStaging, indices.data(), bufferSize);
		vkUnmapMemory(m_VulkanContext->getDevice(), stagingBufferMemory);

		std::tie(m_IndexBuffer, m_IndexBufferMemory) =
			createBuffer(bufferSize, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if (m_IndexBuffer == VK_NULL_HANDLE || m_IndexBufferMemory == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create Index buffer");
			return false;
		}

		if (!copyBuffer(stagingBuffer, m_IndexBuffer, bufferSize))
		{
			CT_ERROR("Failed to copy index buffer");
			return false;
		}
		vkDestroyBuffer(m_VulkanContext->getDevice(), stagingBuffer, nullptr);
		vkFreeMemory(m_VulkanContext->getDevice(), stagingBufferMemory, nullptr);

		return true;
	}

	uint32_t VulkanBuffer::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties)
	{
		VkPhysicalDeviceMemoryProperties memProperties;
		vkGetPhysicalDeviceMemoryProperties(m_VulkanContext->getPhysicalDevice(), &memProperties);

		for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
		{
			if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
			{
				return i;
			}
		}

		return UINT32_MAX;
	}

	std::pair<VkBuffer, VkDeviceMemory> VulkanBuffer::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties)
	{
		VkBufferCreateInfo bufferInfo{
			.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
			.size = size,
			.usage = usage,
			.sharingMode = VK_SHARING_MODE_EXCLUSIVE
		};

		VkBuffer buffer;
		if (vkCreateBuffer(m_VulkanContext->getDevice(), &bufferInfo, nullptr, &buffer) != VK_SUCCESS)
		{
			CT_ERROR("failed to create Buffer");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		VkMemoryRequirements memRequirements;
		vkGetBufferMemoryRequirements(m_VulkanContext->getDevice(), buffer, &memRequirements);

		uint32_t memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);
		if(memoryTypeIndex == UINT32_MAX)
		{
			CT_ERROR("Failed to find suitable memory type for buffer");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		VkMemoryAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
			.allocationSize = memRequirements.size,
			.memoryTypeIndex = memoryTypeIndex
		};
		
		VkDeviceMemory bufferMemory;
		if (vkAllocateMemory(m_VulkanContext->getDevice(), &allocInfo, nullptr, &bufferMemory) != VK_SUCCESS)
		{
			CT_ERROR("Failed to allocate buffer memory");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		if (vkBindBufferMemory(m_VulkanContext->getDevice(), buffer, bufferMemory, 0) != VK_SUCCESS)
		{
			CT_ERROR("Failed to bind Buffermemory");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		return { buffer, bufferMemory };
	}

	bool VulkanBuffer::copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size)
	{
		VkCommandBufferAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = m_CommandPool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1
		};

		VkCommandBuffer commandCopyBuffer;
		vkAllocateCommandBuffers(m_VulkanContext->getDevice(), &allocInfo, &commandCopyBuffer);

		VkCommandBufferBeginInfo beginInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
			.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
		};

		if(vkBeginCommandBuffer(commandCopyBuffer, &beginInfo) != VK_SUCCESS)
		{
			CT_ERROR("Failed to begin command buffer for copy");
			return false;
		}

		VkBufferCopy copyRegion{
			.srcOffset = 0,
			.dstOffset = 0,
			.size = size
		};
		vkCmdCopyBuffer(commandCopyBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

		vkEndCommandBuffer(commandCopyBuffer);

		VkSubmitInfo submitInfo{
			.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
			.commandBufferCount = 1,
			.pCommandBuffers = &commandCopyBuffer
		};

		if(vkQueueSubmit(m_VulkanContext->getGraphicsQueue(), 1, &submitInfo, VK_NULL_HANDLE) != VK_SUCCESS)
		{
			CT_ERROR("Failed to submit copy command buffer");
			return false;
		}
		vkQueueWaitIdle(m_VulkanContext->getGraphicsQueue());

		vkFreeCommandBuffers(m_VulkanContext->getDevice(), m_CommandPool, 1, &commandCopyBuffer);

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
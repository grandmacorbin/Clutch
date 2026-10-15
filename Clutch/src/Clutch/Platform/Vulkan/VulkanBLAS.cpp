#include "ctpch.h"
#include "VulkanBLAS.h"

namespace Clutch {

	void VulkanBLAS::init(const VulkanBuffer* mesh)
	{
		if (!createCommandPool())
		{
			CT_ERROR("Failed to create Command Pool for BLAS!");
			return;
		}

		VkAccelerationStructureGeometryTrianglesDataKHR trianglesData{
			.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR,
			.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT,
			.vertexData = {.deviceAddress = VulkanMemoryUtils::getBufferDeviceAddress(m_VulkanContext, mesh->getVertexBuffer()) },
			.vertexStride = sizeof(Vertex),
			.maxVertex = mesh->getVertexCount() - 1,
			.indexType = VK_INDEX_TYPE_UINT32,
			.indexData = {.deviceAddress = VulkanMemoryUtils::getBufferDeviceAddress(m_VulkanContext, mesh->getIndexBuffer()) },
		};

		VkAccelerationStructureGeometryKHR geometry{
			.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR,
			.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR,
			.geometry = {.triangles = trianglesData },
			.flags = VK_GEOMETRY_OPAQUE_BIT_KHR,
		};

		uint32_t primitiveCount = mesh->getIndexCount() / 3;

		VkAccelerationStructureBuildRangeInfoKHR buildRangeInfo{
			.primitiveCount = primitiveCount,
			.primitiveOffset = 0,
			.firstVertex = 0,
			.transformOffset = 0,
		};

		VkAccelerationStructureBuildGeometryInfoKHR buildInfo{
			.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR,
			.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,
			.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
			.geometryCount = 1,
			.pGeometries = &geometry,
		};

		
		VkAccelerationStructureBuildSizesInfoKHR sizeInfo{
			.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR,
		};
		vkGetAccelerationStructureBuildSizesKHR(m_VulkanContext->getDevice(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &buildInfo, &primitiveCount, &sizeInfo);

		std::tie(m_BLASBuffer, m_BLASBufferMemory) = VulkanMemoryUtils::createBuffer(m_VulkanContext, sizeInfo.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if(m_BLASBuffer == VK_NULL_HANDLE || m_BLASBufferMemory == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create BLAS buffer!");
			return;
		}

		VkAccelerationStructureCreateInfoKHR createInfo{
			.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR,
			.buffer = m_BLASBuffer,
			.size = sizeInfo.accelerationStructureSize,
			.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,
		};

		if (vkCreateAccelerationStructureKHR(m_VulkanContext->getDevice(), &createInfo, nullptr, &m_BLAS) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create bottom level acceleration structure!");
			return;
		}

		VkBuffer scratchBuffer;
		VkDeviceMemory scratchBufferMemory;
		std::tie(scratchBuffer, scratchBufferMemory) = VulkanMemoryUtils::createBuffer(m_VulkanContext, sizeInfo.buildScratchSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if(scratchBuffer == VK_NULL_HANDLE || scratchBufferMemory == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create scratch buffer!");
			return;
		}

		VkDeviceAddress scratchBufferAddress = VulkanMemoryUtils::getBufferDeviceAddress(m_VulkanContext, scratchBuffer);

		VkPhysicalDeviceAccelerationStructurePropertiesKHR asProperties{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR,
		};
		VkPhysicalDeviceProperties2 properties2{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
			.pNext = &asProperties,
		};
		vkGetPhysicalDeviceProperties2(m_VulkanContext->getPhysicalDevice(), &properties2);

		if (scratchBufferAddress % asProperties.minAccelerationStructureScratchOffsetAlignment != 0)
		{
			CT_ERROR("Scratch buffer address is not aligned to minAccelerationStructureScratchOffsetAlignment!");
			vkDestroyBuffer(m_VulkanContext->getDevice(), scratchBuffer, nullptr);
			vkFreeMemory(m_VulkanContext->getDevice(), scratchBufferMemory, nullptr);
			return;
		}
		
		buildInfo.dstAccelerationStructure = m_BLAS;
		buildInfo.scratchData.deviceAddress = scratchBufferAddress;

		const VkAccelerationStructureBuildRangeInfoKHR* buildRangeInfoPtr = &buildRangeInfo;
		VkCommandBuffer commandBuffer = VulkanMemoryUtils::beginSingleTimeCommands(m_VulkanContext, m_CommandPool);
		if(commandBuffer == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to begin command buffer for BLAS build!");
			vkDestroyBuffer(m_VulkanContext->getDevice(), scratchBuffer, nullptr);
			vkFreeMemory(m_VulkanContext->getDevice(), scratchBufferMemory, nullptr);
			return;
		}
		vkCmdBuildAccelerationStructuresKHR(commandBuffer, 1, &buildInfo, &buildRangeInfoPtr);
		VulkanMemoryUtils::endSingleTimeCommands(m_VulkanContext, commandBuffer, m_CommandPool);

		vkDestroyBuffer(m_VulkanContext->getDevice(), scratchBuffer, nullptr);
		vkFreeMemory(m_VulkanContext->getDevice(), scratchBufferMemory, nullptr);

		VkAccelerationStructureDeviceAddressInfoKHR addressInfo{
			.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR,
			.accelerationStructure = m_BLAS,
		};

		m_BLASDeviceAddress = vkGetAccelerationStructureDeviceAddressKHR(m_VulkanContext->getDevice(), &addressInfo);
	}

	void VulkanBLAS::destroy()
	{
		if (m_BLAS != VK_NULL_HANDLE)
		{
			vkDestroyAccelerationStructureKHR(m_VulkanContext->getDevice(), m_BLAS, nullptr);
			m_BLAS = VK_NULL_HANDLE;
		}
		if (m_BLASBuffer != VK_NULL_HANDLE)
		{
			vkDestroyBuffer(m_VulkanContext->getDevice(), m_BLASBuffer, nullptr);
			m_BLASBuffer = VK_NULL_HANDLE;
		}
		if (m_BLASBufferMemory != VK_NULL_HANDLE)
		{
			vkFreeMemory(m_VulkanContext->getDevice(), m_BLASBufferMemory, nullptr);
			m_BLASBufferMemory = VK_NULL_HANDLE;
		}
		if (m_CommandPool != VK_NULL_HANDLE)
		{
			vkDestroyCommandPool(m_VulkanContext->getDevice(), m_CommandPool, nullptr);
			m_CommandPool = VK_NULL_HANDLE;
		}
	}


	bool VulkanBLAS::createCommandPool()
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



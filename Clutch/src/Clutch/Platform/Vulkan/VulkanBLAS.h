#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanMemoryUtils.h"
#include "Clutch/Platform/Vulkan/VulkanBuffer.h"

namespace Clutch {

	class CLUTCH_API VulkanBLAS
	{
	public:
		VulkanBLAS(VulkanContext* context)
			: m_VulkanContext(context)
		{
		}
		~VulkanBLAS()
		{
			destroy();
		}

		void init(const VulkanBuffer* mesh);
		void destroy();

		VkDeviceAddress getBLASDeviceAddress() const { return m_BLASDeviceAddress; }

	private:
		bool createCommandPool();

		VulkanContext* m_VulkanContext;

		VkCommandPool m_CommandPool = VK_NULL_HANDLE;
		VkAccelerationStructureKHR m_BLAS = VK_NULL_HANDLE;
		VkBuffer m_BLASBuffer = VK_NULL_HANDLE;
		VkDeviceMemory m_BLASBufferMemory = VK_NULL_HANDLE;
		VkDeviceAddress m_BLASDeviceAddress = 0;
	};


}



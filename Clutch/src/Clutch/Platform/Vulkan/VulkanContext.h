#pragma once

#include "Clutch/Core.h"
#include "volk.h"
#include "GLFW/glfw3.h"

namespace Clutch {

	class CLUTCH_API VulkanContext
	{
	public:
		VulkanContext()
		{

		}
		~VulkanContext()
		{
			destroy();
		}

		void init();

		void destroy();

		uint32_t getApiVersion() const { return m_ApiVersion; }

		VkInstance getInstance() const { return m_Instance; }

		VkPhysicalDevice getPhysicalDevice() const { return m_PhysicalDevice; }

		VkDevice getDevice() const { return m_Device; }

		uint32_t getGraphicsIndex() const { return m_GraphicsIndex; }

		VkQueue getGraphicsQueue() const { return m_GraphicsQueue; }
		
	private:
		void createInstance();
		void pickPhysicalDevice();
		void createDevice();
		bool isDeviceSuitable(VkPhysicalDevice const physicalDevice);

		uint32_t m_ApiVersion = VK_API_VERSION_1_0;
		VkInstance m_Instance = VK_NULL_HANDLE;
		VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
		VkDevice m_Device = VK_NULL_HANDLE;

		uint32_t m_GraphicsIndex = UINT32_MAX;
		VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
	};

}



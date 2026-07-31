#pragma once

#include "Clutch/Core.h"
#include "volk.h"
#include "GLFW/glfw3.h"

namespace Clutch {

	class CLUTCH_API VulkanContext
	{
	public:
		VulkanContext();
		~VulkanContext();

		void init();
		void present();

		const VkInstance getInstance() { return m_Instance; }
		const VkPhysicalDevice getPhysicalDevice() { return m_PhysicalDevice; }
		const VkDevice getDevice() { return m_Device; }
		const uint32_t getGraphicsIndex() { return m_GraphicsIndex; }
		
	private:
		void createInstance();
		void pickPhysicalDevice();
		void createDevice();
		bool isDeviceSuitable(VkPhysicalDevice const physicalDevice);

		VkInstance m_Instance = VK_NULL_HANDLE;
		VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
		VkDevice m_Device = VK_NULL_HANDLE;

		uint32_t m_GraphicsIndex = UINT32_MAX;
		VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
	};

}



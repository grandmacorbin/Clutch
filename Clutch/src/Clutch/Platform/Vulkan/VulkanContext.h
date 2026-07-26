#pragma once

#include "Clutch/Core.h"
#include "volk.h"
#include "GLFW/glfw3.h"

namespace Clutch {

	class CLUTCH_API VulkanContext
	{
	public:
		VulkanContext(GLFWwindow* windowHandle);
		~VulkanContext();

		void init();
		void present();

	private:
		void createInstance();
		void pickPhysicalDevice();
		void createDevice();
		void createSwapchain();
		bool isDeviceSuitable(VkPhysicalDevice const physicalDevice);

		GLFWwindow* m_WindowHandle;

		VkInstance m_Instance = VK_NULL_HANDLE;
		VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
		VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
		VkDevice m_Device = VK_NULL_HANDLE;

		VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
		VkQueue m_PresentQueue = VK_NULL_HANDLE;

		VkSwapchainKHR m_Swapchain = VK_NULL_HANDLE;
		std::vector<VkImage> m_SwapchainImages;
		std::vector<VkImageView> m_SwapchainImageViews;
	};

}



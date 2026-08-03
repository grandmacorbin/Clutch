#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "GLFW/glfw3.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"

namespace Clutch {

	class CLUTCH_API VulkanSwapchain
	{
	public:
		VulkanSwapchain(VulkanContext* context, GLFWwindow* window) : m_VulkanContext(context), m_Window(window) {

		}
		~VulkanSwapchain() {
			destroy();
		}

		void init();

		void destroy();

		void recreateSwapchain();

		std::vector<VkImage> getImages() const { return m_SwapchainImages; }

		std::vector<VkImageView> getImageViews() const { return m_SwapchainImageViews; }

		VkFormat getImageFormat() const { return m_SwapchainImageFormat; }

		VkColorSpaceKHR getColorSpace() const { return m_SwapchainColorSpace; }

		VkExtent2D getExtent() const { return m_SwapchainExtent; }

		VkSwapchainKHR getSwapchain() const { return m_Swapchain; }

		VkQueue getPresentQueue() const { return m_PresentQueue; }

	private:
		void createSurface();
		void createSwapchain(VkSwapchainKHR oldSwapchain = VK_NULL_HANDLE);
		void createImageViews();
		bool findQueueFamilies();
		VkSurfaceFormatKHR chooseSwapSurfaceFormat(std::vector<VkSurfaceFormatKHR> const& availableFormats);
		VkPresentModeKHR chooseSwapPresentMode(std::vector<VkPresentModeKHR> const& availablePresentModes);
		VkExtent2D chooseSwapExtent(VkSurfaceCapabilitiesKHR const& capabilities);
		uint32_t chooseSwapMinImageCount(VkSurfaceCapabilitiesKHR const& capabilities);
			
		VulkanContext* m_VulkanContext = nullptr;
		GLFWwindow* m_Window = nullptr;
		VkSurfaceKHR m_Surface = nullptr;
		uint32_t m_PresentQueueIndex;
		VkQueue m_PresentQueue = VK_NULL_HANDLE;
		
		VkSwapchainKHR m_Swapchain = VK_NULL_HANDLE;
		std::vector<VkImage> m_SwapchainImages;
		std::vector<VkImageView> m_SwapchainImageViews;
		VkFormat m_SwapchainImageFormat;
		VkColorSpaceKHR m_SwapchainColorSpace;
		VkExtent2D m_SwapchainExtent;
		uint32_t m_MinImageCount = ~0u;
	};


}



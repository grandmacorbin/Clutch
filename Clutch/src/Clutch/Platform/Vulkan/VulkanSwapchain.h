#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "GLFW/glfw3.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanBuffer.h"
#include "Clutch/Platform/Vulkan/VulkanMemoryUtils.h"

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

		uint32_t getMinImageCount() const { return m_MinImageCount; }

		VkQueue getPresentQueue() const { return m_PresentQueue; }

		VkImage getDepthImage() const { return m_DepthImage; }

		VkImageView getDepthImageView() const { return m_DepthImageView; }

		VkFormat getDepthFormat() const { return m_DepthFormat; }

	private:
		void createSurface();
		bool createSwapchain(VkSwapchainKHR oldSwapchain = VK_NULL_HANDLE);
		bool createImageViews();
		bool createDepthResources();
		bool findQueueFamilies();
		VkFormat findDepthFormat();

		VkSurfaceFormatKHR chooseSwapSurfaceFormat(std::vector<VkSurfaceFormatKHR> const& availableFormats);
		VkPresentModeKHR chooseSwapPresentMode(std::vector<VkPresentModeKHR> const& availablePresentModes);
		VkExtent2D chooseSwapExtent(VkSurfaceCapabilitiesKHR const& capabilities);
		uint32_t chooseSwapMinImageCount(VkSurfaceCapabilitiesKHR const& capabilities);
		VkFormat findSupportedFormat(std::vector<VkFormat>& canidates, VkImageTiling tiling, VkFormatFeatureFlags features);
			
		VulkanContext* m_VulkanContext = nullptr;
		GLFWwindow* m_Window = nullptr;
		VkSurfaceKHR m_Surface = nullptr;
		uint32_t m_PresentQueueIndex;
		VkQueue m_PresentQueue = VK_NULL_HANDLE;
		
		VkSwapchainKHR m_Swapchain = VK_NULL_HANDLE;
		std::vector<VkImage> m_SwapchainImages;
		std::vector<VkImageView> m_SwapchainImageViews;
		VkFormat m_SwapchainImageFormat = VK_FORMAT_UNDEFINED;
		VkColorSpaceKHR m_SwapchainColorSpace;
		VkExtent2D m_SwapchainExtent;
		uint32_t m_MinImageCount = ~0u;

		VkImage m_DepthImage = VK_NULL_HANDLE;
		VkDeviceMemory m_DepthImageMemory = VK_NULL_HANDLE;
		VkImageView m_DepthImageView = VK_NULL_HANDLE;
		VkFormat m_DepthFormat = VK_FORMAT_UNDEFINED;
	};


}



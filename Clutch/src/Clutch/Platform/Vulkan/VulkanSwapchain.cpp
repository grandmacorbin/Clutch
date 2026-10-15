#include "ctpch.h"
#include "VulkanSwapchain.h"

namespace Clutch {

	void VulkanSwapchain::init()
	{
		createSurface();
		if (!findQueueFamilies())
		{
			CT_ERROR("Error finding queue to present and do graphics");
			return;
		}
		if (!createSwapchain())
		{
			CT_ERROR("Failed to create Swapchain");
			return;
		}

		if (!createImageViews())
		{
			CT_ERROR("Failed to create Image Views");
			return;
		}

		if (!createDepthResources())
		{
			CT_ERROR("Failed to create Depth Resources");
			return;
		}
	}

	void VulkanSwapchain::destroy()
	{
		if (m_DepthImageView != VK_NULL_HANDLE)
		{
			vkDestroyImageView(m_VulkanContext->getDevice(), m_DepthImageView, nullptr);
			m_DepthImageView = VK_NULL_HANDLE;
		}
		
		if (m_DepthImage != VK_NULL_HANDLE)
		{
			vkDestroyImage(m_VulkanContext->getDevice(), m_DepthImage, nullptr);
			m_DepthImage = VK_NULL_HANDLE;
		}
		
		if (m_DepthImageMemory != VK_NULL_HANDLE)
		{
			vkFreeMemory(m_VulkanContext->getDevice(), m_DepthImageMemory, nullptr);
			m_DepthImageMemory = VK_NULL_HANDLE;
		}

		for (auto& imageView : m_SwapchainImageViews)
		{
			vkDestroyImageView(m_VulkanContext->getDevice(), imageView, nullptr);
		}
		m_SwapchainImageViews.clear();
		if (m_Swapchain != VK_NULL_HANDLE)
		{
			vkDestroySwapchainKHR(m_VulkanContext->getDevice(), m_Swapchain, nullptr);
			m_Swapchain = VK_NULL_HANDLE;
		}
		if (m_Surface != VK_NULL_HANDLE)
		{
			vkDestroySurfaceKHR(m_VulkanContext->getInstance(), m_Surface, nullptr);
			m_Surface = VK_NULL_HANDLE;
		}

		
	}

	void VulkanSwapchain:: recreateSwapchain()
	{
		int width = 0, height = 0;
		glfwGetFramebufferSize(m_Window, &width, &height);
		while (width == 0 || height == 0)
		{
			glfwGetFramebufferSize(m_Window, &width, &height);
			glfwWaitEvents();
		}

		vkDeviceWaitIdle(m_VulkanContext->getDevice());

		for(auto& imageView : m_SwapchainImageViews)
		{
			vkDestroyImageView(m_VulkanContext->getDevice(), imageView, nullptr);
		}
		m_SwapchainImageViews.clear();
		vkDestroyImageView(m_VulkanContext->getDevice(), m_DepthImageView, nullptr);
		vkDestroyImage(m_VulkanContext->getDevice(), m_DepthImage, nullptr);
		vkFreeMemory(m_VulkanContext->getDevice(), m_DepthImageMemory, nullptr);
		
		VkSwapchainKHR oldSwapchain = m_Swapchain;
		createSwapchain(oldSwapchain);

		createImageViews();

		createDepthResources();

		if(oldSwapchain != VK_NULL_HANDLE)
		{
			vkDestroySwapchainKHR(m_VulkanContext->getDevice(), oldSwapchain, nullptr);
		}
	}

	void VulkanSwapchain::createSurface()
	{
		if (glfwCreateWindowSurface(m_VulkanContext->getInstance(), m_Window, nullptr, &m_Surface) != 0)
		{
			CT_ERROR("couldnt create GLFW window");
			return;
		}
	}

	bool VulkanSwapchain::createSwapchain(VkSwapchainKHR oldSwapchain)
	{
		VkSurfaceCapabilitiesKHR surfaceCapabilites;
		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_VulkanContext->getPhysicalDevice(), m_Surface, &surfaceCapabilites);

		m_SwapchainExtent = chooseSwapExtent(surfaceCapabilites);
		m_MinImageCount = chooseSwapMinImageCount(surfaceCapabilites);

		uint32_t formatCount = 0;
		vkGetPhysicalDeviceSurfaceFormatsKHR(m_VulkanContext->getPhysicalDevice(), m_Surface, &formatCount, nullptr);

		std::vector<VkSurfaceFormatKHR> availableFormats(formatCount);
		vkGetPhysicalDeviceSurfaceFormatsKHR(m_VulkanContext->getPhysicalDevice(), m_Surface, &formatCount, availableFormats.data());

		auto surfaceFormat = chooseSwapSurfaceFormat(availableFormats);
		m_SwapchainImageFormat = surfaceFormat.format;
		m_SwapchainColorSpace = surfaceFormat.colorSpace;

		uint32_t presentModeCount = 0;
		vkGetPhysicalDeviceSurfacePresentModesKHR(m_VulkanContext->getPhysicalDevice(), m_Surface, &presentModeCount, nullptr);

		std::vector<VkPresentModeKHR> availablePresentModes(presentModeCount);
		vkGetPhysicalDeviceSurfacePresentModesKHR(m_VulkanContext->getPhysicalDevice(), m_Surface, &presentModeCount, availablePresentModes.data());

		VkSwapchainCreateInfoKHR swapchainCreateInfo{
			.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
			.surface = m_Surface,
			.minImageCount = m_MinImageCount,
			.imageFormat = m_SwapchainImageFormat,
			.imageColorSpace = m_SwapchainColorSpace,
			.imageExtent = m_SwapchainExtent,
			.imageArrayLayers = 1,
			.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
			.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
			.preTransform = surfaceCapabilites.currentTransform,
			.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
			.presentMode = chooseSwapPresentMode(availablePresentModes),
			.clipped = true,
			.oldSwapchain = oldSwapchain
		};

		VkResult result = vkCreateSwapchainKHR(m_VulkanContext->getDevice(), &swapchainCreateInfo, nullptr, &m_Swapchain);
		if (result != VK_SUCCESS)
		{
			CT_ERROR("Failed to create the swapchain");
			return false;
		}

		uint32_t imageCount = 0;
		vkGetSwapchainImagesKHR(m_VulkanContext->getDevice(), m_Swapchain, &imageCount, nullptr);

		m_SwapchainImages.resize(imageCount);
		vkGetSwapchainImagesKHR(m_VulkanContext->getDevice(), m_Swapchain, &imageCount, m_SwapchainImages.data());

		return true;
	}

	bool VulkanSwapchain::createImageViews()
	{
		for (auto& image : m_SwapchainImages)
		{
			VkImageView imageView = VulkanMemoryUtils::createImageView(m_VulkanContext, image, m_SwapchainImageFormat, VK_IMAGE_ASPECT_COLOR_BIT);
			if (imageView == VK_NULL_HANDLE)
			{
				CT_ERROR("Failed to create Image Views");
				return false;
			}
			m_SwapchainImageViews.push_back(imageView);
		}
		return true;
	}

	bool VulkanSwapchain::createDepthResources()
	{
		m_DepthFormat = findDepthFormat();
		if (m_DepthFormat == VK_FORMAT_UNDEFINED)
		{
			CT_ERROR("Failed to find supported depth format");
			return false;
		}

		std::tie(m_DepthImage, m_DepthImageMemory) = VulkanMemoryUtils::createImage(
			m_VulkanContext,
			m_SwapchainExtent.width,
			m_SwapchainExtent.height,
			m_DepthFormat,
			VK_IMAGE_TILING_OPTIMAL,
			VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
		);
		if (m_DepthImage == VK_NULL_HANDLE || m_DepthImageMemory == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create depth image");
			return false;
		}

		m_DepthImageView = VulkanMemoryUtils::createImageView(m_VulkanContext, m_DepthImage, m_DepthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);
		if(m_DepthImageView == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create depth image view");
			return false;
		}

		return true;
	}

	VkFormat VulkanSwapchain::findDepthFormat()
	{
		std::vector<VkFormat> formats = { VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT };
		return findSupportedFormat(formats, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
	}

	VkFormat VulkanSwapchain::findSupportedFormat(std::vector<VkFormat>& canidates, VkImageTiling tiling, VkFormatFeatureFlags features)
	{
		for (const auto format : canidates)
		{
			VkFormatProperties props;
			vkGetPhysicalDeviceFormatProperties(m_VulkanContext->getPhysicalDevice(), format, &props);

			if (((tiling == VK_IMAGE_TILING_LINEAR) && ((props.linearTilingFeatures & features) == features)) ||
				((tiling == VK_IMAGE_TILING_OPTIMAL) && ((props.optimalTilingFeatures & features) == features)))
			{
				return format;
			}
		}

		CT_ERROR("Failed to find supported format");
		return VK_FORMAT_UNDEFINED;
	}

	
	bool VulkanSwapchain::findQueueFamilies()
	{
		VkBool32 result;
		vkGetPhysicalDeviceSurfaceSupportKHR(m_VulkanContext->getPhysicalDevice(), m_VulkanContext->getGraphicsIndex(), m_Surface, &result);
		if (result == VK_FALSE)
		{
			CT_ERROR("Device doesnt support surface presentation");
			return false;
		}
		m_PresentQueueIndex = m_VulkanContext->getGraphicsIndex();
		vkGetDeviceQueue(m_VulkanContext->getDevice(), m_PresentQueueIndex, 0, &m_PresentQueue);
		return true;
	}

	VkSurfaceFormatKHR VulkanSwapchain::chooseSwapSurfaceFormat(std::vector<VkSurfaceFormatKHR> const& availableFormats) 
	{
		const auto formatIt = std::ranges::find_if(
			availableFormats,
			[](const auto& format) { return format.format == VK_FORMAT_B8G8R8A8_SRGB && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; }
		);

		return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
	}

	VkPresentModeKHR VulkanSwapchain::chooseSwapPresentMode(std::vector<VkPresentModeKHR> const& availablePresentModes)
	{
		return std::ranges::any_of(availablePresentModes,
			[](const VkPresentModeKHR value) { return VK_PRESENT_MODE_MAILBOX_KHR == value; }) ?
			VK_PRESENT_MODE_MAILBOX_KHR :
			VK_PRESENT_MODE_FIFO_KHR;
	}

	VkExtent2D VulkanSwapchain::chooseSwapExtent(VkSurfaceCapabilitiesKHR const& capabilities)
	{
		if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
		{
			return capabilities.currentExtent;
		}
		int width, height;
		glfwGetFramebufferSize(m_Window, &width, &height);

		return {
			std::clamp<uint32_t>(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
			std::clamp<uint32_t>(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
		};
	}

	uint32_t VulkanSwapchain::chooseSwapMinImageCount(VkSurfaceCapabilitiesKHR const& capabilities)
	{
		auto minImageCount = std::max(3u, capabilities.minImageCount);
		if ((0 < capabilities.maxImageCount) && (capabilities.maxImageCount < minImageCount))
		{
			minImageCount = capabilities.maxImageCount;
		}

		return minImageCount;
	}
}
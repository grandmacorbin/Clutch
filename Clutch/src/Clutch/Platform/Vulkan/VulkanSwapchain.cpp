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
		createSwapchain();
		createImageViews();
	}

	void VulkanSwapchain::destroy()
	{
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
		vkDeviceWaitIdle(m_VulkanContext->getDevice());

		for(auto& imageView : m_SwapchainImageViews)
		{
			vkDestroyImageView(m_VulkanContext->getDevice(), imageView, nullptr);
		}
		m_SwapchainImageViews.clear();
		
		VkSwapchainKHR oldSwapchain = m_Swapchain;
		createSwapchain(oldSwapchain);

		createImageViews();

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

	void VulkanSwapchain::createSwapchain(VkSwapchainKHR oldSwapchain)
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
			return;
		}

		uint32_t imageCount = 0;
		vkGetSwapchainImagesKHR(m_VulkanContext->getDevice(), m_Swapchain, &imageCount, nullptr);

		m_SwapchainImages.resize(imageCount);
		vkGetSwapchainImagesKHR(m_VulkanContext->getDevice(), m_Swapchain, &imageCount, m_SwapchainImages.data());
	}

	void VulkanSwapchain::createImageViews()
	{
		VkImageViewCreateInfo imageViewCreateInfo{
			.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
			.viewType = VK_IMAGE_VIEW_TYPE_2D,
			.format = m_SwapchainImageFormat,
			.components = { VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY },
			.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1},
		};

		for (auto& image : m_SwapchainImages)
		{
			imageViewCreateInfo.image = image;
			VkImageView imageView;
			if (vkCreateImageView(m_VulkanContext->getDevice(), &imageViewCreateInfo, nullptr, &imageView) != VK_SUCCESS)
			{
				CT_ERROR("Failed to create image view");
				return;
			}

			m_SwapchainImageViews.push_back(imageView);
		}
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
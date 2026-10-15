#pragma once
#include "volk.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"

namespace Clutch {

	class CLUTCH_API VulkanMemoryUtils
	{
	public:
		static std::pair<VkBuffer, VkDeviceMemory> createBuffer(VulkanContext* context, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties);

		static VkDeviceAddress getBufferDeviceAddress(VulkanContext* context, VkBuffer buffer);

		static std::pair<VkImage, VkDeviceMemory> createImage(VulkanContext* context, uint32_t width, uint32_t height,
			VkFormat format, VkImageTiling tiling,
			VkImageUsageFlags usage, VkMemoryPropertyFlags properties);

		static VkImageView createImageView(VulkanContext* context, const VkImage image, VkFormat format, VkImageAspectFlags aspectMask);

		static uint32_t findMemoryType(VulkanContext* context, uint32_t typeFilter, VkMemoryPropertyFlags properties);

		static bool copyBuffer(VulkanContext* context, VkCommandPool commandPool, VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);

		static void transitionImageLayout(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout,
			VkImageAspectFlags aspectMask, VkAccessFlags2 srcAccessMask, VkAccessFlags2 dstAccessMask,
			VkPipelineStageFlags2 srcStageMask, VkPipelineStageFlags2 dstStageMask);

		static void copyBufferToImage(VkCommandBuffer commandBuffer, const VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);

		static VkCommandBuffer beginSingleTimeCommands(VulkanContext* context, VkCommandPool commandpool);

		static void endSingleTimeCommands(VulkanContext* context, VkCommandBuffer commandBuffer, VkCommandPool commandpool);
	};

}



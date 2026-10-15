#include "ctpch.h"
#include "VulkanMemoryUtils.h"


namespace Clutch {

	std::pair<VkBuffer, VkDeviceMemory> VulkanMemoryUtils::createBuffer(VulkanContext* context, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties)
	{
		VkBufferCreateInfo bufferInfo{
			.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
			.size = size,
			.usage = usage,
			.sharingMode = VK_SHARING_MODE_EXCLUSIVE
		};

		VkBuffer buffer;
		if (vkCreateBuffer(context->getDevice(), &bufferInfo, nullptr, &buffer) != VK_SUCCESS)
		{
			CT_ERROR("failed to create Buffer");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		VkMemoryRequirements memRequirements;
		vkGetBufferMemoryRequirements(context->getDevice(), buffer, &memRequirements);

		uint32_t memoryTypeIndex = findMemoryType(context, memRequirements.memoryTypeBits, properties);
		if (memoryTypeIndex == UINT32_MAX)
		{
			CT_ERROR("Failed to find suitable memory type for buffer");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		VkMemoryAllocateFlagsInfo allocFlagsInfo{
			.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO,
		};

		if(usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
		{
			allocFlagsInfo.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
		}

		VkMemoryAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
			.pNext = &allocFlagsInfo,
			.allocationSize = memRequirements.size,
			.memoryTypeIndex = memoryTypeIndex,
			
		};

		VkDeviceMemory bufferMemory;
		if (vkAllocateMemory(context->getDevice(), &allocInfo, nullptr, &bufferMemory) != VK_SUCCESS)
		{
			CT_ERROR("Failed to allocate buffer memory");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		if (vkBindBufferMemory(context->getDevice(), buffer, bufferMemory, 0) != VK_SUCCESS)
		{
			CT_ERROR("Failed to bind Buffermemory");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		return { buffer, bufferMemory };
	}

	VkDeviceAddress VulkanMemoryUtils::getBufferDeviceAddress(VulkanContext* context, VkBuffer buffer)
	{
		VkBufferDeviceAddressInfo bufferDeviceAddressInfo{
			.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
			.buffer = buffer
		};

		return vkGetBufferDeviceAddress(context->getDevice(), &bufferDeviceAddressInfo);
	}

	std::pair<VkImage, VkDeviceMemory> VulkanMemoryUtils::createImage(VulkanContext* context, uint32_t width, uint32_t height,
		VkFormat format, VkImageTiling tiling,
		VkImageUsageFlags usage, VkMemoryPropertyFlags properties)
	{
		VkImageCreateInfo imageInfo{
			.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
			.imageType = VK_IMAGE_TYPE_2D,
			.format = format,
			.extent = {width, height, 1},
			.mipLevels = 1,
			.arrayLayers = 1,
			.samples = VK_SAMPLE_COUNT_1_BIT,
			.tiling = tiling,
			.usage = usage,
			.sharingMode = VK_SHARING_MODE_EXCLUSIVE
		};

		VkImage image;
		if (vkCreateImage(context->getDevice(), &imageInfo, nullptr, &image) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create image");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		VkMemoryRequirements memRequirements;
		vkGetImageMemoryRequirements(context->getDevice(), image, &memRequirements);

		uint32_t memoryTypeIndex = VulkanMemoryUtils::findMemoryType(context, memRequirements.memoryTypeBits, properties);
		if (memoryTypeIndex == UINT32_MAX)
		{
			CT_ERROR("Failed to find suitable memory type for image");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		VkMemoryAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
			.allocationSize = memRequirements.size,
			.memoryTypeIndex = memoryTypeIndex,
		};

		VkDeviceMemory imageMemory;
		if (vkAllocateMemory(context->getDevice(), &allocInfo, nullptr, &imageMemory) != VK_SUCCESS)
		{
			CT_ERROR("Failed to allocate image memory");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		if (vkBindImageMemory(context->getDevice(), image, imageMemory, 0) != VK_SUCCESS)
		{
			CT_ERROR("Failed to bind image memory");
			return { VK_NULL_HANDLE, VK_NULL_HANDLE };
		}

		return { image, imageMemory };
	}

	VkImageView VulkanMemoryUtils::createImageView(VulkanContext* context, const VkImage image, VkFormat format, VkImageAspectFlags aspectMask)
	{
		VkImageViewCreateInfo viewInfo{
			.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
			.image = image,
			.viewType = VK_IMAGE_VIEW_TYPE_2D,
			.format = format,
			.subresourceRange = {.aspectMask = aspectMask, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1},
		};

		VkImageView imageView;
		if (vkCreateImageView(context->getDevice(), &viewInfo, nullptr, &imageView) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create Image view in utils files");
			return VK_NULL_HANDLE;
		}
		return imageView;
	}

	uint32_t VulkanMemoryUtils::findMemoryType(VulkanContext* context, uint32_t typeFilter, VkMemoryPropertyFlags properties)
	{
		VkPhysicalDeviceMemoryProperties memProperties;
		vkGetPhysicalDeviceMemoryProperties(context->getPhysicalDevice(), &memProperties);

		for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
		{
			if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
			{
				return i;
			}
		}

		return UINT32_MAX;
	}

	bool VulkanMemoryUtils::copyBuffer(VulkanContext* context, VkCommandPool commandPool, VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size)
	{
		VkCommandBuffer commandBuffer = beginSingleTimeCommands(context, commandPool);
		if (commandBuffer == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to start single time commands");
			return false;
		}

		VkBufferCopy copyRegion{
			.srcOffset = 0,
			.dstOffset = 0,
			.size = size
		};
		vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

		endSingleTimeCommands(context, commandBuffer, commandPool);

		return true;
	}

	void VulkanMemoryUtils::transitionImageLayout(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout,
		VkImageAspectFlags aspectMask, VkAccessFlags2 srcAccessMask, VkAccessFlags2 dstAccessMask,
		VkPipelineStageFlags2 srcStageMask, VkPipelineStageFlags2 dstStageMask)
	{
		VkImageMemoryBarrier2 barrier{
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
			.srcStageMask = srcStageMask,
			.srcAccessMask = srcAccessMask,
			.dstStageMask = dstStageMask,
			.dstAccessMask = dstAccessMask,
			.oldLayout = oldLayout,
			.newLayout = newLayout,
			.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.image = image,
			.subresourceRange = { .aspectMask = aspectMask, .levelCount = 1, .layerCount = 1 }
		};

		VkDependencyInfo dependencyInfo{
			.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
			.dependencyFlags = 0,
			.imageMemoryBarrierCount = 1,
			.pImageMemoryBarriers = &barrier
		};

		vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);
	}

	void VulkanMemoryUtils::copyBufferToImage(VkCommandBuffer commandBuffer, const VkBuffer buffer, VkImage image, uint32_t width, uint32_t height)
	{
		VkBufferImageCopy region{
			.bufferOffset = 0,
			.bufferRowLength = 0,
			.bufferImageHeight = 0,
			.imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .mipLevel = 0, .baseArrayLayer = 0, .layerCount = 1},
			.imageOffset = {0, 0, 0},
			.imageExtent = {width, height, 1}
		};

		vkCmdCopyBufferToImage(commandBuffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

	}

	VkCommandBuffer VulkanMemoryUtils::beginSingleTimeCommands(VulkanContext* context, VkCommandPool commandpool)
	{
		VkCommandBufferAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = commandpool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1
		};

		VkCommandBuffer commandBuffer;
		vkAllocateCommandBuffers(context->getDevice(), &allocInfo, &commandBuffer);

		VkCommandBufferBeginInfo beginInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
			.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
		};

		if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
		{
			CT_ERROR("Failed to begin command buffer for copy");
			vkFreeCommandBuffers(context->getDevice(), commandpool, 1, &commandBuffer);
			return VK_NULL_HANDLE;
		}

		return commandBuffer;
	}

	void VulkanMemoryUtils::endSingleTimeCommands(VulkanContext* context, VkCommandBuffer commandBuffer, VkCommandPool commandpool)
	{
		vkEndCommandBuffer(commandBuffer);

		VkSubmitInfo submitInfo{
			.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
			.commandBufferCount = 1,
			.pCommandBuffers = &commandBuffer
		};

		if (vkQueueSubmit(context->getGraphicsQueue(), 1, &submitInfo, VK_NULL_HANDLE) != VK_SUCCESS)
		{
			CT_ERROR("Failed to submit copy command buffer");
			vkFreeCommandBuffers(context->getDevice(), commandpool, 1, &commandBuffer);
			return;
		}
		vkQueueWaitIdle(context->getGraphicsQueue());
		vkFreeCommandBuffers(context->getDevice(), commandpool, 1, &commandBuffer);
	}
}
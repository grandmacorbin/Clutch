#include "ctpch.h"
#include "VulkanRenderer.h"


namespace Clutch {

	void VulkanRenderer::Init()
	{
		if(!createSyncObjects())
		{
			CT_ERROR("Failed to create Sync Objects");
			return;
		}
		if (!CreateCommandPool())
		{
			CT_ERROR("Failed to create Command Pool");
			return;
		}
		if (!CreateCommandBuffer())
		{
			CT_ERROR("Failed to create Command Buffer");
			return;
		}
	}

	void VulkanRenderer::destroy()
	{
		vkDeviceWaitIdle(m_VulkanContext->getDevice());

		vkDestroySemaphore(m_VulkanContext->getDevice(), m_PresentCompleteSemaphore, nullptr);
		vkDestroySemaphore(m_VulkanContext->getDevice(), m_RenderFinishedSemaphore, nullptr);
		vkDestroyFence(m_VulkanContext->getDevice(), m_DrawFence, nullptr);

		vkDestroyCommandPool(m_VulkanContext->getDevice(), m_CommandPool, nullptr);
		m_CommandPool = VK_NULL_HANDLE;
	}

	void VulkanRenderer::Render()
	{
		auto fenceResult = vkWaitForFences(m_VulkanContext->getDevice(), 1, &m_DrawFence, VK_TRUE, UINT64_MAX);
		if(fenceResult != VK_SUCCESS)
		{
			CT_ERROR("Failed to wait for fence");
			return;
		}
		vkResetFences(m_VulkanContext->getDevice(), 1, &m_DrawFence);

		uint32_t imageIndex;
		VkResult result = vkAcquireNextImageKHR(m_VulkanContext->getDevice(), m_VulkanSwapchain->getSwapchain(), UINT64_MAX, m_PresentCompleteSemaphore, VK_NULL_HANDLE, &imageIndex);
		if(result != VK_SUCCESS)
		{
			CT_ERROR("Failed to acquire next image");
			return;
		}

		recordCommandBuffer(imageIndex);

		VkPipelineStageFlags waitDestinationStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		const VkSubmitInfo submitInfo{
			.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &m_PresentCompleteSemaphore,
			.pWaitDstStageMask = &waitDestinationStageMask,
			.commandBufferCount = 1,
			.pCommandBuffers = &m_CommandBuffer,
			.signalSemaphoreCount = 1,
			.pSignalSemaphores = &m_RenderFinishedSemaphore
		};

		if (vkQueueSubmit(m_VulkanContext->getGraphicsQueue(), 1, &submitInfo, m_DrawFence) != VK_SUCCESS)
		{
			CT_ERROR("Failed to submit draw command buffer");
			return;
		}

		VkSwapchainKHR swapchain = m_VulkanSwapchain->getSwapchain();
		const VkPresentInfoKHR presentInfo{
			.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &m_RenderFinishedSemaphore,
			.swapchainCount = 1,
			.pSwapchains = &swapchain,
			.pImageIndices = &imageIndex
		};

		if (vkQueuePresentKHR(m_VulkanSwapchain->getPresentQueue(), &presentInfo) != VK_SUCCESS)
		{
			CT_ERROR("Failed to present swapchain image");
			return;
		}
	}

	bool VulkanRenderer::CreateCommandPool()
	{
		VkCommandPoolCreateInfo poolInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
			.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
			.queueFamilyIndex = m_VulkanContext->getGraphicsIndex(),
		};

		if (vkCreateCommandPool(m_VulkanContext->getDevice(), &poolInfo, nullptr, &m_CommandPool) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create Command Pool");
			return false;
		}
		return true;
	}

	bool VulkanRenderer::CreateCommandBuffer()
	{
		VkCommandBufferAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = m_CommandPool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1
		};

		if (vkAllocateCommandBuffers(m_VulkanContext->getDevice(), &allocInfo, &m_CommandBuffer) != VK_SUCCESS)
		{
			CT_ERROR("Failed to allocate Command Buffer");
			return false;
		}
		return true;
	}

	void VulkanRenderer::recordCommandBuffer(uint32_t imageIndex)
	{
		VkCommandBufferBeginInfo beginInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
			.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
		};

		if(vkBeginCommandBuffer(m_CommandBuffer, &beginInfo) != VK_SUCCESS)
		{
			CT_ERROR("Failed to begin recording command buffer");
			return;
		}

		transitionImageLayout(imageIndex,
			VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			{},
			VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);

		VkClearValue clearColor = { 0.0f, 0.0f, 0.0f, 1.0f };
		VkRenderingAttachmentInfo attachmentInfo{
			.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
			.imageView = m_VulkanSwapchain->getImageViews()[imageIndex],
			.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
			.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
			.clearValue = clearColor
		};

		VkRenderingInfo renderingInfo{
			.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
			.renderArea = { .offset = {0, 0}, .extent = m_VulkanSwapchain->getExtent() },
			.layerCount = 1,
			.colorAttachmentCount = 1,
			.pColorAttachments = &attachmentInfo
		};

		vkCmdBeginRendering(m_CommandBuffer, &renderingInfo);
		vkCmdBindPipeline(m_CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_VulkanPipeline->GetPipeline());

		VkViewport viewport{
			.x = 0.0f,
			.y = 0.0f,
			.width = static_cast<float>(m_VulkanSwapchain->getExtent().width),
			.height = static_cast<float>(m_VulkanSwapchain->getExtent().height),
			.minDepth = 0.0f,
			.maxDepth = 1.0f
		};
		vkCmdSetViewport(m_CommandBuffer, 0, 1, &viewport);

		VkRect2D scissor{
			.offset = {0, 0},
			.extent = m_VulkanSwapchain->getExtent()
		};
		vkCmdSetScissor(m_CommandBuffer, 0, 1, &scissor);

		vkCmdDraw(m_CommandBuffer, 3, 1, 0, 0);

		vkCmdEndRendering(m_CommandBuffer);

		transitionImageLayout(imageIndex,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
			VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			{},
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT);

		if(vkEndCommandBuffer(m_CommandBuffer) != VK_SUCCESS)
		{
			CT_ERROR("Failed to record command buffer");
			return;
		}
	}

	void VulkanRenderer::transitionImageLayout(uint32_t imageIndex,
		VkImageLayout oldLayout,
		VkImageLayout newLayout,
		VkAccessFlags2 srcAccessMask,
		VkAccessFlags2 dstAccessMask,
		VkPipelineStageFlags2 srcStageMask,
		VkPipelineStageFlags2 dstStageMask)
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
			.image = m_VulkanSwapchain->getImages()[imageIndex],
			.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
		};

		VkDependencyInfo dependencyInfo{
			.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
			.dependencyFlags = 0,
			.imageMemoryBarrierCount = 1,
			.pImageMemoryBarriers = &barrier
		};

		vkCmdPipelineBarrier2(m_CommandBuffer, &dependencyInfo);
	}

	bool VulkanRenderer::createSyncObjects()
	{
		VkSemaphoreCreateInfo semaphoreCreateInfo{
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
		if (vkCreateSemaphore(m_VulkanContext->getDevice(), &semaphoreCreateInfo, nullptr, &m_PresentCompleteSemaphore) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create Present Complete Semaphore");
			return false;
		}

		if (vkCreateSemaphore(m_VulkanContext->getDevice(), &semaphoreCreateInfo, nullptr, &m_RenderFinishedSemaphore) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create Render Finished Semaphore");
			return false;
		}

		VkFenceCreateInfo fenceCreateInfo{
			.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
			.flags = VK_FENCE_CREATE_SIGNALED_BIT
		};
		if(vkCreateFence(m_VulkanContext->getDevice(), &fenceCreateInfo, nullptr, &m_DrawFence) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create Draw Fence");
			return false;
		}
		return true;
	}
}
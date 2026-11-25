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
		if (!CreateCommandBuffers())
		{
			CT_ERROR("Failed to create Command Buffer");
			return;
		}
	}

	void VulkanRenderer::destroy()
	{
		vkDeviceWaitIdle(m_VulkanContext->getDevice());

		for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			vkDestroySemaphore(m_VulkanContext->getDevice(), m_PresentCompleteSemaphores[i], nullptr);
			vkDestroyFence(m_VulkanContext->getDevice(), m_InFlightFences[i], nullptr);
		}

		for(size_t i = 0; i < m_RenderFinishedSemaphores.size(); i++)
		{
			vkDestroySemaphore(m_VulkanContext->getDevice(), m_RenderFinishedSemaphores[i], nullptr);
		}

		vkDestroyCommandPool(m_VulkanContext->getDevice(), m_CommandPool, nullptr);
		m_CommandPool = VK_NULL_HANDLE;
	}

	void VulkanRenderer::Render()
	{
		auto fenceResult = vkWaitForFences(m_VulkanContext->getDevice(), 1, &m_InFlightFences[m_CurrentFrame], VK_TRUE, UINT64_MAX);
		if(fenceResult != VK_SUCCESS)
		{
			CT_ERROR("Failed to wait for fence");
			return;
		}

		uint32_t imageIndex;
		VkResult result = vkAcquireNextImageKHR(m_VulkanContext->getDevice(), m_VulkanSwapchain->getSwapchain(), UINT64_MAX, m_PresentCompleteSemaphores[m_CurrentFrame], VK_NULL_HANDLE, &imageIndex);
		if(result == VK_ERROR_OUT_OF_DATE_KHR)
		{
			m_VulkanSwapchain->recreateSwapchain();
			if (!recreateSyncObjects())
			{
				CT_ERROR("Failed to recreate sync objects");
				return;
			}
			return;
		}
		else if(result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
		{
			CT_ERROR("Failed to acquire next image");
			return;
		}

		vkResetFences(m_VulkanContext->getDevice(), 1, &m_InFlightFences[m_CurrentFrame]);

		recordCommandBuffer(imageIndex);

		VkPipelineStageFlags waitDestinationStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		const VkSubmitInfo submitInfo{
			.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &m_PresentCompleteSemaphores[m_CurrentFrame],
			.pWaitDstStageMask = &waitDestinationStageMask,
			.commandBufferCount = 1,
			.pCommandBuffers = &m_CommandBuffers[m_CurrentFrame],
			.signalSemaphoreCount = 1,
			.pSignalSemaphores = &m_RenderFinishedSemaphores[imageIndex]
		};

		if (vkQueueSubmit(m_VulkanContext->getGraphicsQueue(), 1, &submitInfo, m_InFlightFences[m_CurrentFrame]) != VK_SUCCESS)
		{
			CT_ERROR("Failed to submit draw command buffer");
			return;
		}

		VkSwapchainKHR swapchain = m_VulkanSwapchain->getSwapchain();
		const VkPresentInfoKHR presentInfo{
			.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &m_RenderFinishedSemaphores[imageIndex],
			.swapchainCount = 1,
			.pSwapchains = &swapchain,
			.pImageIndices = &imageIndex
		};

		result = vkQueuePresentKHR(m_VulkanSwapchain->getPresentQueue(), &presentInfo);

		if(result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR)
		{
			m_VulkanSwapchain->recreateSwapchain();
			if (!recreateSyncObjects())
			{
				CT_ERROR("Failed to recreate sync objects");
				return;
			}
		}
		else if (result != VK_SUCCESS)
		{
			CT_ERROR("Failed to present swapchain image");
			return;
		}

		m_CurrentFrame = (m_CurrentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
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

	bool VulkanRenderer::CreateCommandBuffers()
	{
		m_CommandBuffers.resize(MAX_FRAMES_IN_FLIGHT);

		VkCommandBufferAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = m_CommandPool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = MAX_FRAMES_IN_FLIGHT
		};

		if (vkAllocateCommandBuffers(m_VulkanContext->getDevice(), &allocInfo, m_CommandBuffers.data()) != VK_SUCCESS)
		{
			CT_ERROR("Failed to allocate Command Buffers");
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

		m_VulkanShadowMap->update(m_CurrentFrame);
		m_VulkanUniformBuffer->updateUniformBuffers(m_CurrentFrame);
		m_VulkanGridPass->update(m_CurrentFrame);
		m_VulkanSkyboxPass->update(m_CurrentFrame);

		if(vkBeginCommandBuffer(m_CommandBuffers[m_CurrentFrame], &beginInfo) != VK_SUCCESS)
		{
			CT_ERROR("Failed to begin recording command buffer");
			return;
		}

		m_VulkanTLAS->build(m_CommandBuffers[m_CurrentFrame], m_CurrentFrame);

		m_VulkanShadowMap->render(m_CommandBuffers[m_CurrentFrame], m_CurrentFrame);

		transitionImageLayout(imageIndex,
			VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			{},
			VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);

		VkImage depthImage = m_VulkanSwapchain->getDepthImage();
		VulkanMemoryUtils::transitionImageLayout(m_CommandBuffers[m_CurrentFrame], depthImage,
			VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT,
			VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
			VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
			VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT);

		VkClearValue clearColor = { 0.0f, 0.0f, 0.0f, 1.0f };
		VkClearValue clearDepth = { 1.0f, 0 };

		VkImageView depthImageView = m_VulkanSwapchain->getDepthImageView();
		VkRenderingAttachmentInfo depthAttachmentInfo{
			.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
			.imageView = depthImageView,
			.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
			.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
			.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
			.clearValue = clearDepth
		};

		VkRenderingAttachmentInfo attachmentInfo{
			.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
			.imageView = m_VulkanSwapchain->getImageViews()[imageIndex],
			.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
			.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
			.clearValue = clearColor,
		};

		VkRenderingInfo renderingInfo{
			.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
			.renderArea = { .offset = {0, 0}, .extent = m_VulkanSwapchain->getExtent() },
			.layerCount = 1,
			.colorAttachmentCount = 1,
			.pColorAttachments = &attachmentInfo,
			.pDepthAttachment = &depthAttachmentInfo
		};

		vkCmdBeginRendering(m_CommandBuffers[m_CurrentFrame], &renderingInfo);

		m_VulkanImGui->newFrame();

		VkViewport viewport{
			.x = 0.0f,
			.y = 0.0f,
			.width = static_cast<float>(m_VulkanSwapchain->getExtent().width),
			.height = static_cast<float>(m_VulkanSwapchain->getExtent().height),
			.minDepth = 0.0f,
			.maxDepth = 1.0f
		};
		vkCmdSetViewport(m_CommandBuffers[m_CurrentFrame], 0, 1, &viewport);

		VkRect2D scissor{
			.offset = {0, 0},
			.extent = m_VulkanSwapchain->getExtent()
		};
		vkCmdSetScissor(m_CommandBuffers[m_CurrentFrame], 0, 1, &scissor);

		m_VulkanSkyboxPass->render(m_CommandBuffers[m_CurrentFrame], m_CurrentFrame);

		VkDescriptorSet descriptorSet = m_VulkanUniformBuffer->getDescriptorSets()[m_CurrentFrame];
		vkCmdBindDescriptorSets(m_CommandBuffers[m_CurrentFrame],
			VK_PIPELINE_BIND_POINT_GRAPHICS, m_VulkanPipeline->getPipelineLayout(),
			0, 1, &descriptorSet, 0, nullptr);

		vkCmdBindPipeline(m_CommandBuffers[m_CurrentFrame], VK_PIPELINE_BIND_POINT_GRAPHICS, m_VulkanPipeline->GetPipeline());

		const auto& sceneObjects = m_Scene->getSceneObjects();
		for (uint32_t objectIndex = 0; objectIndex < sceneObjects.size(); objectIndex++)
		{
			const auto& object = sceneObjects[objectIndex];
			if (!object->isVisible())
				continue;

			struct ObjectPushConstants
			{
				glm::mat4 model;
				float isEmissive;
				uint32_t objectIndex; // index into the object data buffer (material lookup)
				float isSelected;     // draws the editor highlight
			} pushConstants{ object->getTransformMatrix(), object->isEmissive() ? 1.0f : 0.0f,
				std::min(objectIndex, VulkanTLAS::MAX_INSTANCES - 1),
				object.get() == m_Scene->getSelectedObject() ? 1.0f : 0.0f };

			vkCmdPushConstants(m_CommandBuffers[m_CurrentFrame], m_VulkanPipeline->getPipelineLayout(),
				VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(pushConstants), &pushConstants);

			VkDescriptorSet materialSet = object->getMaterialDescriptorSet();
			vkCmdBindDescriptorSets(m_CommandBuffers[m_CurrentFrame], VK_PIPELINE_BIND_POINT_GRAPHICS, m_VulkanPipeline->getPipelineLayout(),
				1, 1, &materialSet, 0, nullptr);

			const VulkanBuffer* mesh = object->getMesh();

			VkBuffer vertexBuffers[] = { mesh->getVertexBuffer() };
			VkDeviceSize offsets[] = { 0 };
			vkCmdBindVertexBuffers(m_CommandBuffers[m_CurrentFrame], 0, 1, vertexBuffers, offsets);
			vkCmdBindIndexBuffer(m_CommandBuffers[m_CurrentFrame], mesh->getIndexBuffer(), 0, VK_INDEX_TYPE_UINT32);

			vkCmdDrawIndexed(m_CommandBuffers[m_CurrentFrame], mesh->getIndexCount(), 1, 0, 0, 0);
		}
		
		m_VulkanGridPass->render(m_CommandBuffers[m_CurrentFrame], m_CurrentFrame);

		m_VulkanImGui->render(m_CommandBuffers[m_CurrentFrame]);

		vkCmdEndRendering(m_CommandBuffers[m_CurrentFrame]);

		transitionImageLayout(imageIndex,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
			VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			{},
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT);

		if(vkEndCommandBuffer(m_CommandBuffers[m_CurrentFrame]) != VK_SUCCESS)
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
		VulkanMemoryUtils::transitionImageLayout(m_CommandBuffers[m_CurrentFrame],
			m_VulkanSwapchain->getImages()[imageIndex], oldLayout, newLayout,
			VK_IMAGE_ASPECT_COLOR_BIT, srcAccessMask, dstAccessMask, srcStageMask, dstStageMask);
	}

	bool VulkanRenderer::createSyncObjects()
	{
		VkSemaphoreCreateInfo semaphoreCreateInfo{
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };

		for (size_t i = 0; i < m_VulkanSwapchain->getImages().size(); i++)
		{
			VkSemaphore renderFinishedSemaphore;
			if (vkCreateSemaphore(m_VulkanContext->getDevice(), &semaphoreCreateInfo, nullptr, &renderFinishedSemaphore) != VK_SUCCESS)
			{
				CT_ERROR("Failed to create Render Finished Semaphore");
				return false;
			}

			m_RenderFinishedSemaphores.push_back(renderFinishedSemaphore);
		}

		VkFenceCreateInfo fenceCreateInfo{
			.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
			.flags = VK_FENCE_CREATE_SIGNALED_BIT
		};

		for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			VkSemaphore presentCompleteSemaphore;
			if (vkCreateSemaphore(m_VulkanContext->getDevice(), &semaphoreCreateInfo, nullptr, &presentCompleteSemaphore) != VK_SUCCESS)
			{
				CT_ERROR("Failed to create Render Finished Semaphore");
				return false;
			}

			m_PresentCompleteSemaphores.push_back(presentCompleteSemaphore);

			VkFence drawFence;
			if(vkCreateFence(m_VulkanContext->getDevice(), &fenceCreateInfo, nullptr, &drawFence) != VK_SUCCESS)
			{
				CT_ERROR("Failed to create Draw Fence");
				return false;
			}

			m_InFlightFences.push_back(drawFence);
		}

		return true;
	}

	bool VulkanRenderer::recreateSyncObjects()
	{
		for (size_t i = 0; i < m_RenderFinishedSemaphores.size(); i++)
		{
			vkDestroySemaphore(m_VulkanContext->getDevice(), m_RenderFinishedSemaphores[i], nullptr);
		}
		m_RenderFinishedSemaphores.clear();

		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			vkDestroySemaphore(m_VulkanContext->getDevice(), m_PresentCompleteSemaphores[i], nullptr);
			vkDestroyFence(m_VulkanContext->getDevice(), m_InFlightFences[i], nullptr);
		}
		m_PresentCompleteSemaphores.clear();
		m_InFlightFences.clear();

		return createSyncObjects();
	}

}
#include "ctpch.h"
#include "VulkanShadowMap.h"
#include "glm/gtc/matrix_transform.hpp"
#include "Clutch/Platform/Vulkan/VulkanRenderer.h"

namespace Clutch {

	void VulkanShadowMap::init()
	{
		if (!createShadowMapImage())
		{
			CT_ERROR("Failed to create shadwo map image");
			return;
		}
		if (!createShadowMapSampler())
		{
			CT_ERROR("Failed to create shadow Map sampler");
			return;
		}
		if (!createUniformBuffers())
		{
			CT_ERROR("Failed to create Uniform Buffers");
			return;
		}
		if (!createDescriptorPool())
		{
			CT_ERROR("Failed to create Descriptor Pool");
			return;
		}
		if (!createDescriptorSets())
		{
			CT_ERROR("Failed to create Descriptor Sets");
			return;
		}
	}

	void VulkanShadowMap::destroy()
	{
		for (size_t i = 0; i < m_UniformBuffers.size(); i++)
		{
			vkUnmapMemory(m_VulkanContext->getDevice(), m_UniformBuffersMemory[i]);
			vkDestroyBuffer(m_VulkanContext->getDevice(), m_UniformBuffers[i], nullptr);
			vkFreeMemory(m_VulkanContext->getDevice(), m_UniformBuffersMemory[i], nullptr);
		}
		m_UniformBuffers.clear();
		m_UniformBuffersMemory.clear();
		m_UniformBuffersMapped.clear();

		if (m_DescriptorPool != VK_NULL_HANDLE)
		{
			vkDestroyDescriptorPool(m_VulkanContext->getDevice(), m_DescriptorPool, nullptr);
			m_DescriptorPool = VK_NULL_HANDLE;
		}

		if (m_ShadowMapSampler != VK_NULL_HANDLE)
		{
			vkDestroySampler(m_VulkanContext->getDevice(), m_ShadowMapSampler, nullptr);
			m_ShadowMapSampler = VK_NULL_HANDLE;
		}

		if (m_ShadowMapImageView != VK_NULL_HANDLE)
		{
			vkDestroyImageView(m_VulkanContext->getDevice(), m_ShadowMapImageView, nullptr);
			m_ShadowMapImageView = VK_NULL_HANDLE;
		}

		if (m_ShadowMapImage != VK_NULL_HANDLE)
		{
			vkDestroyImage(m_VulkanContext->getDevice(), m_ShadowMapImage, nullptr);
			m_ShadowMapImage = VK_NULL_HANDLE;
		}

		if (m_ShadowMapImageMemory != VK_NULL_HANDLE)
		{
			vkFreeMemory(m_VulkanContext->getDevice(), m_ShadowMapImageMemory, nullptr);
			m_ShadowMapImageMemory = VK_NULL_HANDLE;
		}
	}

	void VulkanShadowMap::update(uint32_t currentFrame)
	{
		glm::vec3 lightDir = glm::vec3(0.5f, -1.0f, -0.0f);
		for (const auto& light : m_Scene->getLights())
		{
			if (light->type == lightType::directional)
			{
				lightDir = light->direction;
				break;
			}
		}

		glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
		if (glm::abs(glm::dot(lightDir, up)) > 0.99f)
		{
			up = glm::vec3(0.0f, 0.0f, 1.0f);
		}

		// Unproject the camera's clip-space frustum corners into world space
		glm::mat4 camInvViewProj = glm::inverse(m_Camera->getProjMatrix() * m_Camera->getViewMatrix());
		std::array<glm::vec3, 8> frustumCorners;
		int cornerIndex = 0;
		for (int x = 0; x <= 1; x++)
		{
			for (int y = 0; y <= 1; y++)
			{
				for (int z = 0; z <= 1; z++)
				{
					glm::vec4 corner = camInvViewProj * glm::vec4(
						x == 0 ? -1.0f : 1.0f,
						y == 0 ? -1.0f : 1.0f,
						static_cast<float>(z),
						1.0f);
					frustumCorners[cornerIndex++] = glm::vec3(corner) / corner.w;
				}
			}
		}

		glm::vec3 frustumCenter(0.0f);
		for (const auto& corner : frustumCorners)
		{
			frustumCenter += corner;
		}
		frustumCenter /= 8.0f;

		glm::mat4 lightView = glm::lookAt(frustumCenter - lightDir * SHADOW_DISTANCE, frustumCenter, up);

		// Fit the shadow's ortho box tightly around the camera's frustum, in light space
		glm::vec3 minBounds(std::numeric_limits<float>::max());
		glm::vec3 maxBounds(std::numeric_limits<float>::lowest());
		for (const auto& corner : frustumCorners)
		{
			glm::vec3 lightSpaceCorner = glm::vec3(lightView * glm::vec4(corner, 1.0f));
			minBounds = glm::min(minBounds, lightSpaceCorner);
			maxBounds = glm::max(maxBounds, lightSpaceCorner);
		}

		// Pad the box so shadow casters just outside the visible frustum aren't lost.
		// Extending toward the light (maxBounds.z) matters most: an object positioned
		// between the light and the visible area can still cast a shadow onto it,
		// even if the object itself is currently off-screen.
		glm::vec3 boundsSize = maxBounds - minBounds;
		constexpr float lateralPaddingFactor = 0.25f;
		constexpr float casterPadding = 20.0f;

		minBounds.x -= boundsSize.x * lateralPaddingFactor;
		maxBounds.x += boundsSize.x * lateralPaddingFactor;
		minBounds.y -= boundsSize.y * lateralPaddingFactor;
		maxBounds.y += boundsSize.y * lateralPaddingFactor;
		maxBounds.z += casterPadding;

		glm::mat4 lightProj = glm::ortho(minBounds.x, maxBounds.x, minBounds.y, maxBounds.y, -maxBounds.z, -minBounds.z);
		lightProj[1][1] *= -1;

		m_LightSpaceMatrix = lightProj * lightView;

		ShadowMapUniformBufferObject ubo{};
		ubo.lightSpaceMatrix = m_LightSpaceMatrix;
		memcpy(m_UniformBuffersMapped[currentFrame], &ubo, sizeof(ubo));
	}

	void VulkanShadowMap::render(VkCommandBuffer commandBuffer, uint32_t currentFrame)
	{
		VulkanMemoryUtils::transitionImageLayout(commandBuffer, m_ShadowMapImage,
			VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
			VK_IMAGE_ASPECT_DEPTH_BIT,
			VK_ACCESS_2_NONE, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
			VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
			VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT
		);

		VkClearValue clearDepth = { 1.0f, 0.0f };

		VkRenderingAttachmentInfo depthAttachmentInfo{
			.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
			.imageView = m_ShadowMapImageView,
			.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
			.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
			.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
			.clearValue = clearDepth,
		};

		VkRenderingInfo renderingInfo{
			.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
			.renderArea = {.offset = {0,0}, .extent = { SHADOW_MAP_SIZE, SHADOW_MAP_SIZE }},
			.layerCount = 1,
			.colorAttachmentCount = 0,
			.pColorAttachments = nullptr,
			.pDepthAttachment = &depthAttachmentInfo,
		};

		vkCmdBeginRendering(commandBuffer, &renderingInfo);

		VkViewport viewport{
		.x = 0.0f, .y = 0.0f,
		.width = static_cast<float>(SHADOW_MAP_SIZE),
		.height = static_cast<float>(SHADOW_MAP_SIZE),
		.minDepth = 0.0f, .maxDepth = 1.0f
		};
		vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

		VkRect2D scissor{ .offset = {0, 0}, .extent = { SHADOW_MAP_SIZE, SHADOW_MAP_SIZE } };
		vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

		vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_VulkanShadowPipeline->GetPipeline());
		vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_VulkanShadowPipeline->getPipelineLayout(),
			0, 1, &m_DescriptorSets[currentFrame], 0, nullptr);

		for (const auto& object : m_Scene->getSceneObjects())
		{
			if (!object->isVisible())
				continue;

			glm::mat4 model = object->getTransformMatrix();
			vkCmdPushConstants(commandBuffer, m_VulkanShadowPipeline->getPipelineLayout(),
				VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(glm::mat4), &model);

			const VulkanBuffer* mesh = object->getMesh();

			VkBuffer vertexBuffers[] = { mesh->getVertexBuffer() };
			VkDeviceSize offsets[] = { 0 };
			vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);
			vkCmdBindIndexBuffer(commandBuffer, mesh->getIndexBuffer(), 0, VK_INDEX_TYPE_UINT32);

			vkCmdDrawIndexed(commandBuffer, mesh->getIndexCount(), 1, 0, 0, 0);
		}

		vkCmdEndRendering(commandBuffer);

		VulkanMemoryUtils::transitionImageLayout(commandBuffer, m_ShadowMapImage,
			VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT,
			VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_2_SHADER_READ_BIT,
			VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
			VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
	}

	bool VulkanShadowMap::createShadowMapImage()
	{
		std::tie(m_ShadowMapImage, m_ShadowMapImageMemory) = VulkanMemoryUtils::createImage(
			m_VulkanContext,
			SHADOW_MAP_SIZE,
			SHADOW_MAP_SIZE,
			VK_FORMAT_D32_SFLOAT,
			VK_IMAGE_TILING_OPTIMAL,
			VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
		);

		m_ShadowMapImageView = VulkanMemoryUtils::createImageView(m_VulkanContext, m_ShadowMapImage,
			VK_FORMAT_D32_SFLOAT, VK_IMAGE_ASPECT_DEPTH_BIT);

		if (m_ShadowMapImage == VK_NULL_HANDLE || m_ShadowMapImageMemory == VK_NULL_HANDLE || m_ShadowMapImageView == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to create shadow map image");
			return false;
		}

		return true;
	}

	bool VulkanShadowMap::createShadowMapSampler()
	{
		VkSamplerCreateInfo samplerInfo{
			.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
			.magFilter = VK_FILTER_LINEAR,
			.minFilter = VK_FILTER_LINEAR,
			.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
			.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
			.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
			.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
			.compareEnable = VK_FALSE,
			.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE,
		};

		if (vkCreateSampler(m_VulkanContext->getDevice(), &samplerInfo, nullptr, &m_ShadowMapSampler) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create shadow map sampler");
			return false;
		}

		return true;
	}

	bool VulkanShadowMap::createUniformBuffers()
	{
		for (size_t i = 0; i < VulkanRenderer::MAX_FRAMES_IN_FLIGHT; i++)
		{
			VkDeviceSize bufferSize = sizeof(ShadowMapUniformBufferObject);
			auto [buffer, bufferMemory] =
				VulkanMemoryUtils::createBuffer(m_VulkanContext, bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);


			m_UniformBuffers.emplace_back(buffer);
			m_UniformBuffersMemory.emplace_back(bufferMemory);
			void* data;
			vkMapMemory(m_VulkanContext->getDevice(), bufferMemory, 0, bufferSize, 0, &data);
			m_UniformBuffersMapped.push_back(data);
		}

		return true;
	}

	bool VulkanShadowMap::createDescriptorPool()
	{
		VkDescriptorPoolSize poolSize{
			.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
			.descriptorCount = VulkanRenderer::MAX_FRAMES_IN_FLIGHT
		};

		VkDescriptorPoolCreateInfo poolInfo{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
			.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
			.maxSets = VulkanRenderer::MAX_FRAMES_IN_FLIGHT,
			.poolSizeCount = 1,
			.pPoolSizes = &poolSize
		};

		if (vkCreateDescriptorPool(m_VulkanContext->getDevice(), &poolInfo, nullptr, &m_DescriptorPool) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create DescriptorPool");
			return false;
		}

		return true;
	}

	bool VulkanShadowMap::createDescriptorSets()
	{
		std::vector<VkDescriptorSetLayout> layouts(VulkanRenderer::MAX_FRAMES_IN_FLIGHT, m_VulkanShadowPipeline->getDescriptorSetLayout());
		VkDescriptorSetAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
			.descriptorPool = m_DescriptorPool,
			.descriptorSetCount = static_cast<uint32_t>(layouts.size()),
			.pSetLayouts = layouts.data()
		};

		m_DescriptorSets.resize(VulkanRenderer::MAX_FRAMES_IN_FLIGHT);
		if (vkAllocateDescriptorSets(m_VulkanContext->getDevice(), &allocInfo, m_DescriptorSets.data()) != VK_SUCCESS)
		{
			CT_ERROR("Failed to allocate Desriptor sets");
			return false;
		}

		for (size_t i = 0; i < VulkanRenderer::MAX_FRAMES_IN_FLIGHT; i++)
		{
			VkDescriptorBufferInfo bufferInfo{
				.buffer = m_UniformBuffers[i],
				.offset = 0,
				.range = sizeof(ShadowMapUniformBufferObject)
			};
			VkWriteDescriptorSet descriptorWrite{
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet = m_DescriptorSets[i],
				.dstBinding = 0,
				.dstArrayElement = 0,
				.descriptorCount = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
				.pBufferInfo = &bufferInfo
			};

			vkUpdateDescriptorSets(m_VulkanContext->getDevice(), 1, &descriptorWrite, 0, 0);
		}

		return true;
	}
	
}
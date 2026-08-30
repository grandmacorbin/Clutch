#include "ctpch.h"
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "VulkanUniformBuffer.h"
#include "Clutch/Platform/Vulkan/VulkanRenderer.h"

namespace Clutch {

	void VulkanUniformBuffer::init()
	{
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

	void VulkanUniformBuffer::destroy()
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
			
	}

	bool VulkanUniformBuffer::createUniformBuffers()
	{
		for (size_t i = 0; i < VulkanRenderer::MAX_FRAMES_IN_FLIGHT; i++)
		{
			VkDeviceSize bufferSize = sizeof(UniformBufferObject);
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

	bool VulkanUniformBuffer::createDescriptorPool()
	{
		VkDescriptorPoolSize poolSizes[] = {
			{ .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
			.descriptorCount = VulkanRenderer::MAX_FRAMES_IN_FLIGHT },
			{.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.descriptorCount = VulkanRenderer::MAX_FRAMES_IN_FLIGHT },
		};

		VkDescriptorPoolCreateInfo poolInfo{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
			.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
			.maxSets = VulkanRenderer::MAX_FRAMES_IN_FLIGHT,
			.poolSizeCount = 2,
			.pPoolSizes = poolSizes
		};

		if (vkCreateDescriptorPool(m_VulkanContext->getDevice(), &poolInfo, nullptr, &m_DescriptorPool) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create DescriptorPool");
			return false;
		}

		return true;
	}

	bool VulkanUniformBuffer::createDescriptorSets()
	{
		std::vector<VkDescriptorSetLayout> layouts(VulkanRenderer::MAX_FRAMES_IN_FLIGHT, m_VulkanPipeline->getDescriptorSetLayout());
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
				.range = sizeof(UniformBufferObject)
			};

			VkDescriptorImageInfo imageInfo{
				.sampler = m_ShadowMap->getShadowMapSampler(),
				.imageView = m_ShadowMap->getShadowMapImageView(),
				.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			};

			VkWriteDescriptorSet writes[] = {
				{
					.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
					.dstSet = m_DescriptorSets[i],
					.dstBinding = 0,
					.dstArrayElement = 0,
					.descriptorCount = 1,
					.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
					.pBufferInfo = &bufferInfo
				},
				{
					.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
					.dstSet = m_DescriptorSets[i],
					.dstBinding = 1,
					.dstArrayElement = 0,
					.descriptorCount = 1,
					.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
					.pImageInfo = &imageInfo
				}
			};

			vkUpdateDescriptorSets(m_VulkanContext->getDevice(), 2, writes, 0, 0);
		}

		return true;
	}

	void VulkanUniformBuffer::updateUniformBuffers(uint32_t currentImage)
	{
		static auto startTime = std::chrono::high_resolution_clock::now();

		auto currentTime = std::chrono::high_resolution_clock::now();
		float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

		UniformBufferObject ubo{};
		ubo.view = m_Camera->getViewMatrix();
		ubo.proj = m_Camera->getProjMatrix();
		ubo.viewPos = glm::vec4(m_Camera->getPosition(), 1.0f);
		ubo.lightSpaceMatrix = m_ShadowMap->getLightSpaceMatrix();

		const auto& lights = m_Scene->getLights();
		int count = std::min(static_cast<int>(lights.size()), MAX_LIGHTS);
		for (int i = 0; i < count; i++)
		{
			float typeFlag = (lights[i]->type == lightType::directional) ? 1.0f : 0.0f;
			glm::vec3 posOrDir = (lights[i]->type == lightType::directional) ? lights[i]->direction : lights[i]->position;
			ubo.lightPosOrDir[i] = glm::vec4(posOrDir, typeFlag);
			ubo.lightColor[i] = glm::vec4(lights[i]->color, 1.0f);
			
		}
		ubo.lightCount = count;

		memcpy(m_UniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
	}

}
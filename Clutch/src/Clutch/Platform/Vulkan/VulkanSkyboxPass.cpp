#include "ctpch.h"
#include "VulkanSkyboxPass.h"
#include "Clutch/Platform/Vulkan/VulkanRenderer.h"

namespace Clutch {

	void VulkanSkyboxPass::init()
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

	void VulkanSkyboxPass::destroy()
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

	void VulkanSkyboxPass::update(uint32_t currentFrame)
	{
		SkyboxUniformBufferObject subo{};
		subo.cameraPos = glm::vec4(m_Camera->getPosition(), 1.0f);
		subo.invViewProj = glm::inverse(m_Camera->getProjMatrix() * m_Camera->getViewMatrix());
		subo.horizonColor = glm::vec4(m_Scene->getHorizonColor(), 1.0f);
		subo.zenithColor = glm::vec4(m_Scene->getZenithColor(), 1.0f);
		subo.starParams = glm::vec4(m_Scene->getStarIntensity(), m_Scene->getStarDensity(), 0.0f, 0.0f);

		memcpy(m_UniformBuffersMapped[currentFrame], &subo, sizeof(subo));
	}

	void VulkanSkyboxPass::render(VkCommandBuffer commandBuffer, uint32_t currentFrame)
	{
		vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_VulkanSkyboxPipeline->GetPipeline());

		vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_VulkanSkyboxPipeline->getPipelineLayout(), 0, 1, &m_DescriptorSets[currentFrame], 0, nullptr);

		vkCmdDraw(commandBuffer, 3, 1, 0, 0);
	}

	bool VulkanSkyboxPass::createUniformBuffers()
	{
		for (size_t i = 0; i < VulkanRenderer::MAX_FRAMES_IN_FLIGHT; i++)
		{
			VkDeviceSize bufferSize = sizeof(SkyboxUniformBufferObject);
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

	bool VulkanSkyboxPass::createDescriptorPool()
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

	bool VulkanSkyboxPass::createDescriptorSets()
	{
		std::vector<VkDescriptorSetLayout> layouts(VulkanRenderer::MAX_FRAMES_IN_FLIGHT, m_VulkanSkyboxPipeline->getDescriptorSetLayout());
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
				.range = sizeof(SkyboxUniformBufferObject)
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

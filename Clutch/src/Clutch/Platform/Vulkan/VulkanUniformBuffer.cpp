#include "ctpch.h"
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "VulkanUniformBuffer.h"
#include "Clutch/Platform/Vulkan/VulkanRenderer.h"
#include "Clutch/Platform/Vulkan/VulkanTexture.h"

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
			.descriptorCount = VulkanRenderer::MAX_FRAMES_IN_FLIGHT * (1 + MAX_TEXTURES) },
			{.type = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
			.descriptorCount = VulkanRenderer::MAX_FRAMES_IN_FLIGHT },
			{.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
			.descriptorCount = VulkanRenderer::MAX_FRAMES_IN_FLIGHT },
		};

		VkDescriptorPoolCreateInfo poolInfo{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
			.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
			.maxSets = VulkanRenderer::MAX_FRAMES_IN_FLIGHT,
			.poolSizeCount = 4,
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

			// Each frame in flight has its own TLAS, so set i points at TLAS i
			VkAccelerationStructureKHR tlas = m_TLAS->getTLAS(static_cast<uint32_t>(i));
			VkWriteDescriptorSetAccelerationStructureKHR tlasInfo{
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR,
				.accelerationStructureCount = 1,
				.pAccelerationStructures = &tlas,
			};

			VkDescriptorBufferInfo objectDataInfo{
				.buffer = m_TLAS->getObjectDataBuffer(static_cast<uint32_t>(i)),
				.offset = 0,
				.range = VK_WHOLE_SIZE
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
				},
				{
					.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
					.pNext = &tlasInfo,
					.dstSet = m_DescriptorSets[i],
					.dstBinding = 2,
					.dstArrayElement = 0,
					.descriptorCount = 1,
					.descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
				},
				{
					.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
					.dstSet = m_DescriptorSets[i],
					.dstBinding = 3,
					.dstArrayElement = 0,
					.descriptorCount = 1,
					.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
					.pBufferInfo = &objectDataInfo
				}
			};

			vkUpdateDescriptorSets(m_VulkanContext->getDevice(), 4, writes, 0, 0);
		}

		m_WrittenTextureCount.assign(VulkanRenderer::MAX_FRAMES_IN_FLIGHT, 0);
		for (uint32_t i = 0; i < VulkanRenderer::MAX_FRAMES_IN_FLIGHT; i++)
			writeTextureArray(i);

		return true;
	}

	void VulkanUniformBuffer::writeTextureArray(uint32_t frame)
	{
		// Every slot must hold a valid texture, so unused slots get the default white texture.
		// Only called for a frame whose fence has been waited on, so its set isn't in use by the GPU.
		uint32_t textureCount = std::min(m_Scene->getTextureCount(), MAX_TEXTURES);
		if (m_Scene->getTextureCount() > MAX_TEXTURES)
			CT_WARN("Scene has {0} textures but only {1} fit in the texture array", m_Scene->getTextureCount(), MAX_TEXTURES);

		std::vector<VkDescriptorImageInfo> imageInfos(MAX_TEXTURES);
		for (uint32_t t = 0; t < MAX_TEXTURES; t++)
		{
			VulkanTexture* texture = m_Scene->getTexture(t < textureCount ? t : 0);
			imageInfos[t] = VkDescriptorImageInfo{
				.sampler = texture->getSampler(),
				.imageView = texture->getImageView(),
				.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			};
		}

		VkWriteDescriptorSet write{
			.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
			.dstSet = m_DescriptorSets[frame],
			.dstBinding = 4,
			.dstArrayElement = 0,
			.descriptorCount = MAX_TEXTURES,
			.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.pImageInfo = imageInfos.data(),
		};
		vkUpdateDescriptorSets(m_VulkanContext->getDevice(), 1, &write, 0, nullptr);

		m_WrittenTextureCount[frame] = m_Scene->getTextureCount();
	}

	void VulkanUniformBuffer::updateUniformBuffers(uint32_t currentImage)
	{
		static auto startTime = std::chrono::high_resolution_clock::now();

		auto currentTime = std::chrono::high_resolution_clock::now();
		float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

		// Textures loaded since this frame's set was last written (e.g. in a layer's OnAttach)
		if (m_WrittenTextureCount[currentImage] != m_Scene->getTextureCount())
			writeTextureArray(currentImage);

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
		ubo.useRayTracedShadows = m_Scene->getUseRayTracedShadows() ? 1 : 0;
		ubo.useRayTracedReflections = m_Scene->getUseRayTracedReflections() ? 1 : 0;
		ubo.skyHorizon = glm::vec4(m_Scene->getHorizonColor(), 1.0f);
		ubo.skyZenith = glm::vec4(m_Scene->getZenithColor(), 1.0f);

		memcpy(m_UniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
	}

}
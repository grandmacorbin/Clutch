#include "ctpch.h"
#include "Clutch/Platform/Vulkan/VulkanPostProcess.h"
#include "Clutch/Platform/Vulkan/VulkanMemoryUtils.h"

namespace Clutch {

	namespace {
		// Must match the AA_* defines in PostProcess.slang
		constexpr int SHADER_AA_OFF = 0;
		constexpr int SHADER_AA_FXAA = 1;
		constexpr int SHADER_AA_SSAA = 2;

		struct PostProcessPushConstants
		{
			int mode;
			int scale;
			float texelSize[2];
		};
	}

	uint32_t VulkanPostProcess::supersamplingScale(AntiAliasing mode)
	{
		switch (mode)
		{
		case AntiAliasing::SSAA2x: return 2;
		case AntiAliasing::SSAA3x: return 3;
		default: return 1;
		}
	}

	void VulkanPostProcess::init()
	{
		if (!createSampler())
		{
			CT_ERROR("Failed to create post-process sampler");
			return;
		}
		if (!createDescriptorSet())
		{
			CT_ERROR("Failed to create post-process descriptor set");
			return;
		}
		prepare(AntiAliasing::Off);
	}

	void VulkanPostProcess::destroy()
	{
		destroyTargets();
		if (m_DescriptorPool != VK_NULL_HANDLE)
		{
			vkDestroyDescriptorPool(m_VulkanContext->getDevice(), m_DescriptorPool, nullptr);
			m_DescriptorPool = VK_NULL_HANDLE;
			m_DescriptorSet = VK_NULL_HANDLE;
		}
		if (m_Sampler != VK_NULL_HANDLE)
		{
			vkDestroySampler(m_VulkanContext->getDevice(), m_Sampler, nullptr);
			m_Sampler = VK_NULL_HANDLE;
		}
	}

	void VulkanPostProcess::prepare(AntiAliasing mode)
	{
		m_Mode = mode;

		VkExtent2D windowExtent = m_VulkanSwapchain->getExtent();
		uint32_t scale = supersamplingScale(mode);
		VkExtent2D wanted = { windowExtent.width * scale, windowExtent.height * scale };
		if (m_ColorImage != VK_NULL_HANDLE && wanted.width == m_Extent.width && wanted.height == m_Extent.height)
			return;

		// Frames still in flight may be reading the old images
		vkDeviceWaitIdle(m_VulkanContext->getDevice());
		destroyTargets();
		if (!createTargets(wanted))
		{
			CT_ERROR("Failed to create offscreen render targets ({0}x{1})", wanted.width, wanted.height);
			return;
		}
		updateDescriptorSet();
	}

	void VulkanPostProcess::render(VkCommandBuffer commandBuffer)
	{
		PostProcessPushConstants push{};
		switch (m_Mode)
		{
		case AntiAliasing::FXAA:   push.mode = SHADER_AA_FXAA; break;
		case AntiAliasing::SSAA2x:
		case AntiAliasing::SSAA3x: push.mode = SHADER_AA_SSAA; break;
		default:                   push.mode = SHADER_AA_OFF; break;
		}
		push.scale = static_cast<int>(supersamplingScale(m_Mode));
		push.texelSize[0] = 1.0f / static_cast<float>(m_Extent.width);
		push.texelSize[1] = 1.0f / static_cast<float>(m_Extent.height);

		vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline->GetPipeline());
		vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline->getPipelineLayout(),
			0, 1, &m_DescriptorSet, 0, nullptr);
		vkCmdPushConstants(commandBuffer, m_Pipeline->getPipelineLayout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
		vkCmdDraw(commandBuffer, 3, 1, 0, 0); // full-screen triangle, positions come from the vertex index
	}

	bool VulkanPostProcess::createSampler()
	{
		// Linear filtering for FXAA's in-between samples; clamp so edge pixels don't wrap around
		VkSamplerCreateInfo samplerInfo{
			.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
			.magFilter = VK_FILTER_LINEAR,
			.minFilter = VK_FILTER_LINEAR,
			.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
			.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
			.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
			.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
			.maxLod = 0.0f,
		};
		return vkCreateSampler(m_VulkanContext->getDevice(), &samplerInfo, nullptr, &m_Sampler) == VK_SUCCESS;
	}

	bool VulkanPostProcess::createDescriptorSet()
	{
		VkDescriptorPoolSize poolSize{ .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = 1 };
		VkDescriptorPoolCreateInfo poolInfo{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
			.maxSets = 1,
			.poolSizeCount = 1,
			.pPoolSizes = &poolSize,
		};
		if (vkCreateDescriptorPool(m_VulkanContext->getDevice(), &poolInfo, nullptr, &m_DescriptorPool) != VK_SUCCESS)
			return false;

		VkDescriptorSetLayout layout = m_Pipeline->getDescriptorSetLayout();
		VkDescriptorSetAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
			.descriptorPool = m_DescriptorPool,
			.descriptorSetCount = 1,
			.pSetLayouts = &layout,
		};
		return vkAllocateDescriptorSets(m_VulkanContext->getDevice(), &allocInfo, &m_DescriptorSet) == VK_SUCCESS;
	}

	bool VulkanPostProcess::createTargets(VkExtent2D extent)
	{
		m_Extent = extent;

		// Same formats as the swapchain, so every existing scene pipeline can draw into these unchanged
		VkFormat colorFormat = m_VulkanSwapchain->getImageFormat();
		std::tie(m_ColorImage, m_ColorImageMemory) = VulkanMemoryUtils::createImage(m_VulkanContext, extent.width, extent.height,
			colorFormat, VK_IMAGE_TILING_OPTIMAL,
			VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if (m_ColorImage == VK_NULL_HANDLE)
			return false;
		m_ColorImageView = VulkanMemoryUtils::createImageView(m_VulkanContext, m_ColorImage, colorFormat, VK_IMAGE_ASPECT_COLOR_BIT);

		VkFormat depthFormat = m_VulkanSwapchain->getDepthFormat();
		std::tie(m_DepthImage, m_DepthImageMemory) = VulkanMemoryUtils::createImage(m_VulkanContext, extent.width, extent.height,
			depthFormat, VK_IMAGE_TILING_OPTIMAL,
			VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if (m_DepthImage == VK_NULL_HANDLE)
			return false;
		m_DepthImageView = VulkanMemoryUtils::createImageView(m_VulkanContext, m_DepthImage, depthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);

		return m_ColorImageView != VK_NULL_HANDLE && m_DepthImageView != VK_NULL_HANDLE;
	}

	void VulkanPostProcess::destroyTargets()
	{
		VkDevice device = m_VulkanContext->getDevice();
		if (m_ColorImageView != VK_NULL_HANDLE) { vkDestroyImageView(device, m_ColorImageView, nullptr); m_ColorImageView = VK_NULL_HANDLE; }
		if (m_ColorImage != VK_NULL_HANDLE) { vkDestroyImage(device, m_ColorImage, nullptr); m_ColorImage = VK_NULL_HANDLE; }
		if (m_ColorImageMemory != VK_NULL_HANDLE) { vkFreeMemory(device, m_ColorImageMemory, nullptr); m_ColorImageMemory = VK_NULL_HANDLE; }
		if (m_DepthImageView != VK_NULL_HANDLE) { vkDestroyImageView(device, m_DepthImageView, nullptr); m_DepthImageView = VK_NULL_HANDLE; }
		if (m_DepthImage != VK_NULL_HANDLE) { vkDestroyImage(device, m_DepthImage, nullptr); m_DepthImage = VK_NULL_HANDLE; }
		if (m_DepthImageMemory != VK_NULL_HANDLE) { vkFreeMemory(device, m_DepthImageMemory, nullptr); m_DepthImageMemory = VK_NULL_HANDLE; }
		m_Extent = { 0, 0 };
	}

	void VulkanPostProcess::updateDescriptorSet()
	{
		VkDescriptorImageInfo imageInfo{
			.sampler = m_Sampler,
			.imageView = m_ColorImageView,
			.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
		};
		VkWriteDescriptorSet write{
			.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
			.dstSet = m_DescriptorSet,
			.dstBinding = 0,
			.descriptorCount = 1,
			.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.pImageInfo = &imageInfo,
		};
		vkUpdateDescriptorSets(m_VulkanContext->getDevice(), 1, &write, 0, nullptr);
	}

}

#include "ctpch.h"
#include "VulkanMaterial.h"

namespace Clutch {

	void VulkanMaterial::init()
	{
		if (!createDescriptorPool())
		{
			CT_ERROR("Failed to create Material Descriptor Pool");
			return;
		}
		if (!createDescriptorSet())
		{
			CT_ERROR("Failed to create Material Descriptor Set");
			return;
		}
	}

	void VulkanMaterial::destroy()
	{
		if (m_DescriptorPool != VK_NULL_HANDLE)
		{
			vkDestroyDescriptorPool(m_VulkanContext->getDevice(), m_DescriptorPool, nullptr);
			m_DescriptorPool = VK_NULL_HANDLE;
		}
	}

	bool VulkanMaterial::createDescriptorPool()
	{
		VkDescriptorPoolSize poolSize{
			.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.descriptorCount = 1
		};

		VkDescriptorPoolCreateInfo poolInfo{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
			.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
			.maxSets = 1,
			.poolSizeCount = 1,
			.pPoolSizes = &poolSize
		};

		if (vkCreateDescriptorPool(m_VulkanContext->getDevice(), &poolInfo, nullptr, &m_DescriptorPool) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create Material Descriptor Pool");
			return false;
		}

		return true;
	}

	bool VulkanMaterial::createDescriptorSet()
	{
		VkDescriptorSetLayout layout = m_VulkanPipeline->getObjectDescriptorSetLayout();
		VkDescriptorSetAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
			.descriptorPool = m_DescriptorPool,
			.descriptorSetCount = 1,
			.pSetLayouts = &layout
		};

		if (vkAllocateDescriptorSets(m_VulkanContext->getDevice(), &allocInfo, &m_DescriptorSet) != VK_SUCCESS)
		{
			CT_ERROR("Failed to allocate Material Descriptor Set");
			return false;
		}

		VkDescriptorImageInfo imageInfo{
			.sampler = m_Texture->getSampler(),
			.imageView = m_Texture->getImageView(),
			.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		};

		VkWriteDescriptorSet write{
			.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
			.dstSet = m_DescriptorSet,
			.dstBinding = 0,
			.dstArrayElement = 0,
			.descriptorCount = 1,
			.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.pImageInfo = &imageInfo
		};

		vkUpdateDescriptorSets(m_VulkanContext->getDevice(), 1, &write, 0, 0);

		return true;
	}

}

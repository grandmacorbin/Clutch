#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanPipeline.h"
#include "Clutch/Platform/Vulkan/VulkanTexture.h"

namespace Clutch {

	class CLUTCH_API VulkanMaterial
	{
	public:
		VulkanMaterial(VulkanContext* context, VulkanPipeline* pipeline, VulkanTexture* texture)
			: m_VulkanContext(context), m_VulkanPipeline(pipeline), m_Texture(texture)
		{
		}
		~VulkanMaterial()
		{
			destroy();
		}

		void init();
		void destroy();

		VkDescriptorSet getDescriptorSet() const { return m_DescriptorSet; }

	private:
		bool createDescriptorPool();
		bool createDescriptorSet();

		VulkanContext* m_VulkanContext;
		VulkanPipeline* m_VulkanPipeline;
		VulkanTexture* m_Texture;

		VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
		VkDescriptorSet m_DescriptorSet = VK_NULL_HANDLE;
	};

}

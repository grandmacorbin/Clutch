#pragma once
#include "volk.h"
#include "Clutch/Core.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanSwapchain.h"
#include "Clutch/Platform/Vulkan/VulkanBuffer.h"


namespace Clutch {

	class CLUTCH_API VulkanPipeline
	{
	public:
		VulkanPipeline(VulkanContext* context, VulkanSwapchain* swapchain) 
			: m_VulkanContext(context), m_VulkanSwapchain(swapchain)
		{

		}
		~VulkanPipeline()
		{
			destroy();
		}

		void Init();

		void destroy();

		VkDescriptorSetLayout getDescriptorSetLayout() const { return m_DescriptorSetLayout; }

		VkPipelineLayout getPipelineLayout() const { return m_GraphicsPipelineLayout; }

		VkPipeline GetPipeline() const { return m_GraphicsPipeline; }


	private:
		bool createDescriptorLayout();
		bool createPipelineLayout();
		bool createPipeline();
		VkShaderModule CreateShaderModule(const std::vector<char>& code) const;
		static std::vector<char> readFile(const std::string& filename);

		VkDescriptorSetLayout m_DescriptorSetLayout;
		VkPipelineLayout m_GraphicsPipelineLayout;
		VkPipeline m_GraphicsPipeline;
		VulkanContext* m_VulkanContext;
		VulkanSwapchain* m_VulkanSwapchain;

	};

}



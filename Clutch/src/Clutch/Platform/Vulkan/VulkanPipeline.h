#pragma once
#include "volk.h"
#include "Clutch/Core.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanSwapchain.h"
#include "Clutch/Platform/Vulkan/VulkanBuffer.h"


namespace Clutch {

	struct VulkanPipelineConfig {
		std::string shaderPath;
		VkVertexInputBindingDescription bindingDescription{};
		std::vector<VkVertexInputAttributeDescription> attributeDescriptions;
		bool hasVertexInput = true;
		bool hasColorAttachment = true;
		bool blendEnable = false;
		bool depthTestEnable = true;
		bool depthWriteEnable = true;
		VkCullModeFlags cullMode = VK_CULL_MODE_BACK_BIT;
		VkFormat depthFormatOverride = VK_FORMAT_UNDEFINED;
		std::vector<VkDescriptorSetLayoutBinding> descriptorBindings;
		std::vector<VkDescriptorSetLayoutBinding> objectDescriptorBindings;
		uint32_t pushConstantSize = 0;
		VkShaderStageFlags pushConstantStageFlags = VK_SHADER_STAGE_VERTEX_BIT;
	};

	class CLUTCH_API VulkanPipeline
	{
	public:
		VulkanPipeline(VulkanContext* context, VulkanSwapchain* swapchain, VulkanPipelineConfig config) 
			: m_VulkanContext(context), m_VulkanSwapchain(swapchain), m_PipelineConfig(config)
		{

		}
		~VulkanPipeline()
		{
			destroy();
		}

		void Init();

		void destroy();

		VkDescriptorSetLayout getDescriptorSetLayout() const { return m_DescriptorSetLayout; }

		VkDescriptorSetLayout getObjectDescriptorSetLayout() const { return m_ObjectDescriptorSetLayout; }

		VkPipelineLayout getPipelineLayout() const { return m_GraphicsPipelineLayout; }

		VkPipeline GetPipeline() const { return m_GraphicsPipeline; }


	private:
		bool createDescriptorLayout();
		bool createPipelineLayout();
		bool createPipeline();
		VkShaderModule CreateShaderModule(const std::vector<char>& code) const;
		static std::vector<char> readFile(const std::string& filename);

		VkDescriptorSetLayout m_DescriptorSetLayout = VK_NULL_HANDLE;
		VkDescriptorSetLayout m_ObjectDescriptorSetLayout = VK_NULL_HANDLE;
		VkPipelineLayout m_GraphicsPipelineLayout;
		VkPipeline m_GraphicsPipeline;
		VulkanContext* m_VulkanContext;
		VulkanSwapchain* m_VulkanSwapchain;
		VulkanPipelineConfig m_PipelineConfig;

	};

}



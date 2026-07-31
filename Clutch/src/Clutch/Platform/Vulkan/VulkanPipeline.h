#pragma once
#include "volk.h"
#include "Clutch/Core.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"


namespace Clutch {

	class CLUTCH_API VulkanPipeline
	{
	public:
		VulkanPipeline(VulkanContext* context) : m_VulkanContext(context)
		{

		}
		~VulkanPipeline()
		{

		}

		void Init();

		VkPipeline GetPipeline() { return m_GraphicsPipeline; }


	private:
		bool CreatePipelineLayout();
		bool CreatePipeline();
		VkShaderModule CreateShaderModule(const std::vector<char>& code) const;
		static std::vector<char> readFile(const std::string& filename);

		VkPipelineLayout m_GraphicsPipelineLayout;
		VkPipeline m_GraphicsPipeline;
		VulkanContext* m_VulkanContext;

	};

}



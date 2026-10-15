#include "ctpch.h"
#include "VulkanPipeline.h"
#include "fstream"


namespace Clutch {

	void VulkanPipeline::Init()
	{
		if (!createDescriptorLayout())
		{
			CT_ERROR("Failed to create Descriptor Set Layout");
			return;
		}
		
		if (!createPipelineLayout())
		{
			CT_ERROR("Failed to create Pipeline Layout");
			return;
		}

		if (!createPipeline())
		{
			CT_ERROR("Failed to create Pipeline");
			return;
		}
	}

	void VulkanPipeline::destroy()
	{
		if (m_DescriptorSetLayout != VK_NULL_HANDLE)
		{
			vkDestroyDescriptorSetLayout(m_VulkanContext->getDevice(), m_DescriptorSetLayout, nullptr);
			m_DescriptorSetLayout = VK_NULL_HANDLE;
		}

		if (m_ObjectDescriptorSetLayout != VK_NULL_HANDLE)
		{
			vkDestroyDescriptorSetLayout(m_VulkanContext->getDevice(), m_ObjectDescriptorSetLayout, nullptr);
			m_ObjectDescriptorSetLayout = VK_NULL_HANDLE;
		}

		if (m_GraphicsPipeline != VK_NULL_HANDLE)
		{
			vkDestroyPipeline(m_VulkanContext->getDevice(), m_GraphicsPipeline, nullptr);
			m_GraphicsPipeline = VK_NULL_HANDLE;
		}
		if (m_GraphicsPipelineLayout != VK_NULL_HANDLE)
		{
			vkDestroyPipelineLayout(m_VulkanContext->getDevice(), m_GraphicsPipelineLayout, nullptr);
			m_GraphicsPipelineLayout = VK_NULL_HANDLE;
		}
	}

	bool VulkanPipeline::createDescriptorLayout()
	{
		VkDescriptorSetLayoutCreateInfo layoutInfo{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
			.bindingCount = static_cast<uint32_t>(m_PipelineConfig.descriptorBindings.size()),
			.pBindings = m_PipelineConfig.descriptorBindings.data(),
		};

		if (vkCreateDescriptorSetLayout(m_VulkanContext->getDevice(), &layoutInfo, nullptr, &m_DescriptorSetLayout) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create Descriptor Set Layout");
			return false;
		}

		if (!m_PipelineConfig.objectDescriptorBindings.empty())
		{
			VkDescriptorSetLayoutCreateInfo objectLayoutInfo{
				.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
				.bindingCount = static_cast<uint32_t>(m_PipelineConfig.objectDescriptorBindings.size()),
				.pBindings = m_PipelineConfig.objectDescriptorBindings.data(),
			};

			if (vkCreateDescriptorSetLayout(m_VulkanContext->getDevice(), &objectLayoutInfo, nullptr, &m_ObjectDescriptorSetLayout) != VK_SUCCESS)
			{
				CT_ERROR("Failed to create Object Descriptor Set Layout");
				return false;
			}
		}

		return true;
	}

	bool VulkanPipeline::createPipelineLayout()
	{
		VkPushConstantRange pushConstantRange{
			.stageFlags = m_PipelineConfig.pushConstantStageFlags,
			.offset = 0,
			.size = m_PipelineConfig.pushConstantSize
		};

		VkDescriptorSetLayout setLayouts[] = { m_DescriptorSetLayout, m_ObjectDescriptorSetLayout };
		bool hasObjectSet = m_ObjectDescriptorSetLayout != VK_NULL_HANDLE;

		VkPipelineLayoutCreateInfo pipelineLayoutInfo{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
			.setLayoutCount = hasObjectSet ? 2u : 1u,
			.pSetLayouts = setLayouts,
			.pushConstantRangeCount = m_PipelineConfig.pushConstantSize > 0 ? 1u : 0u,
			.pPushConstantRanges = m_PipelineConfig.pushConstantSize > 0 ? &pushConstantRange : nullptr
		};

		if (vkCreatePipelineLayout(m_VulkanContext->getDevice(), &pipelineLayoutInfo, nullptr, &m_GraphicsPipelineLayout) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create layout");
			return false;
		}

		return true;
	}

	bool VulkanPipeline::createPipeline()
	{
		VkShaderModule shaderModule = CreateShaderModule(readFile(m_PipelineConfig.shaderPath));
		if (shaderModule == nullptr) {
			CT_ERROR("Failed to createShader Module");
			return false;
		}

		VkPipelineShaderStageCreateInfo vertShaderStageInfo{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_VERTEX_BIT,
			.module = shaderModule,
			.pName = "vertMain"
		};
		

		VkPipelineShaderStageCreateInfo fragShaderStageInfo{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
			.module = shaderModule,
			.pName = "fragMain"
		};

		VkPipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

		std::vector<VkDynamicState> dynamicStates = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };

		VkPipelineDynamicStateCreateInfo dynamicState{ .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()), .pDynamicStates = dynamicStates.data() };

		VkPipelineVertexInputStateCreateInfo vertexInputInfo{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		};

		if (m_PipelineConfig.hasVertexInput)
		{
			vertexInputInfo.vertexBindingDescriptionCount = 1;
			vertexInputInfo.pVertexBindingDescriptions = &m_PipelineConfig.bindingDescription;
			vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(m_PipelineConfig.attributeDescriptions.size());
			vertexInputInfo.pVertexAttributeDescriptions = m_PipelineConfig.attributeDescriptions.data();
		}
		

		VkPipelineDepthStencilStateCreateInfo depthStencil{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
			.depthTestEnable = m_PipelineConfig.depthTestEnable ? VK_TRUE : VK_FALSE,
			.depthWriteEnable = m_PipelineConfig.depthWriteEnable ? VK_TRUE : VK_FALSE,
			.depthCompareOp = VK_COMPARE_OP_LESS,
			.depthBoundsTestEnable = VK_FALSE,
			.stencilTestEnable = VK_FALSE,
		};

		VkPipelineInputAssemblyStateCreateInfo inputAssembly{ .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };

		//VkViewport viewport{ 0.0f, 0.0f, static_cast<float>(m_VulkanSwapchain->getExtent().width), static_cast<float>(m_VulkanSwapchain->getExtent().height), 0.0f, 1.0f)) };

		//VkRect2D scissor{ VkOffset2D{0, 0}, m_VulkanSwapchain->getExtent() };

		VkPipelineViewportStateCreateInfo viewportState{ .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 };

		VkPipelineRasterizationStateCreateInfo rasterizer{ 
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
			.depthClampEnable = VK_FALSE,
			.rasterizerDiscardEnable = VK_FALSE,
			.polygonMode = VK_POLYGON_MODE_FILL,
			.cullMode = m_PipelineConfig.cullMode,
			.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
			.depthBiasEnable = VK_FALSE,
			.lineWidth = 1.0f
		};

		VkPipelineMultisampleStateCreateInfo multiSampling{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
			.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
			.sampleShadingEnable = VK_FALSE
		};

		// VkPipelineDepthStencilStateCreateInfo *Add later

		VkPipelineColorBlendAttachmentState colorBlendAttachment{
			.blendEnable = m_PipelineConfig.blendEnable ? VK_TRUE : VK_FALSE,
			.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
			.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
			.colorBlendOp = VK_BLEND_OP_ADD,
			.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
			.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
			.alphaBlendOp = VK_BLEND_OP_ADD,
			.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
		};

		VkPipelineColorBlendStateCreateInfo colorBlending{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
			.logicOpEnable = VK_FALSE,
			.logicOp = VK_LOGIC_OP_COPY,
			.attachmentCount = m_PipelineConfig.hasColorAttachment ? 1u : 0u,
			.pAttachments = m_PipelineConfig.hasColorAttachment ? &colorBlendAttachment : nullptr
		};

		VkFormat depthFormat = m_PipelineConfig.depthFormatOverride != VK_FORMAT_UNDEFINED 
			? m_PipelineConfig.depthFormatOverride : m_VulkanSwapchain->getDepthFormat();
		VkFormat colorFormat = m_VulkanSwapchain->getImageFormat();

		VkPipelineRenderingCreateInfo pipelineRenderingCreateInfo{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
			.colorAttachmentCount = m_PipelineConfig.hasColorAttachment ? 1u : 0u,
			.pColorAttachmentFormats = m_PipelineConfig.hasColorAttachment ? &colorFormat : nullptr,
			.depthAttachmentFormat = depthFormat
		};

		VkGraphicsPipelineCreateInfo pipelineCreateInfo{
			.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
			.pNext = &pipelineRenderingCreateInfo,
			.stageCount = 2,
			.pStages = shaderStages,
			.pVertexInputState = &vertexInputInfo,
			.pInputAssemblyState = &inputAssembly,
			.pViewportState = &viewportState,
			.pRasterizationState = &rasterizer,
			.pMultisampleState = &multiSampling,
			.pDepthStencilState = &depthStencil,
			.pColorBlendState = &colorBlending,
			.pDynamicState = &dynamicState,
			.layout = m_GraphicsPipelineLayout,
			.renderPass = nullptr
		};
		
		VkResult result = vkCreateGraphicsPipelines(m_VulkanContext->getDevice(), nullptr, 1, &pipelineCreateInfo, nullptr, &m_GraphicsPipeline);
		vkDestroyShaderModule(m_VulkanContext->getDevice(), shaderModule, nullptr);

		if (result != VK_SUCCESS)
		{
			
			CT_ERROR("Failed to create Pipeline");
			return false;
		}
		return true;
	}

	VkShaderModule VulkanPipeline::CreateShaderModule(const std::vector<char>& code) const
	{
		VkShaderModuleCreateInfo createInfo{
			.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
			.codeSize = code.size() * sizeof(char),
			.pCode = reinterpret_cast<const uint32_t*>(code.data())
		};

		VkShaderModule shaderModule;
		if (vkCreateShaderModule(m_VulkanContext->getDevice(), &createInfo, nullptr, &shaderModule) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create shader module");
			return nullptr;
		}

		return shaderModule;
	}

	std::vector<char> VulkanPipeline::readFile(const std::string& filename)
	{
		std::ifstream file(filename, std::ios::ate | std::ios::binary);

		if (!file.is_open())
		{
			CT_ERROR("Failed to open file");
			return {};
		}

		std::vector<char> buffer(file.tellg());
		file.seekg(0, std::ios::beg);
		file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));

		file.close();
		return buffer;
	}
}
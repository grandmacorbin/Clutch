#include "ctpch.h"
#include "VulkanPipeline.h"
#include "fstream"


namespace Clutch {

	void VulkanPipeline::Init()
	{
		if (!CreatePipelineLayout())
		{
			CT_ERROR("Failed to create Pipeline Layout");
			return;
		}

		if (!CreatePipeline())
		{
			CT_ERROR("Failed to create Pipeline");
			return;
		}
	}

	bool VulkanPipeline::CreatePipelineLayout()
	{

	}

	bool VulkanPipeline::CreatePipeline()
	{

	}

	VkShaderModule VulkanPipeline::CreateShaderModule(const std::vector<char>& code) const
	{

	}

	std::vector<char> readFile(const std::string& filename)
	{
		std::ifstream file(filename, std::ios::ate | std::ios::binary);

		if (!file.is_open())
		{
			CT_ERROR("Failed to open file");
			throw std::runtime_error("failed to open file");
		}

		std::vector<char> buffer(file.tellg());
		file.seekg(0, std::ios::beg);
		file.read(buffer.data(), static_cast<std::streamsize>(buffer.size());

		file.close();
		return buffer;
	}
}
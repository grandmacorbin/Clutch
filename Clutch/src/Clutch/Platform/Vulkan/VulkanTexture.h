#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "glm/glm.hpp"
#include "Clutch/Platform/Vulkan/VulkanContext.h"

namespace Clutch {

	class CLUTCH_API VulkanTexture
	{
	public:
		VulkanTexture(VulkanContext* context, const std::string& filepath)
			: m_VulkanContext(context), m_FilePath(filepath)
		{
		}
		VulkanTexture(VulkanContext* context, glm::vec4 color)
			: m_VulkanContext(context), m_SolidColor(color)
		{
		}
		// Texture from pixels made in code: width * height RGBA8 values, row by row from the top
		VulkanTexture(VulkanContext* context, uint32_t width, uint32_t height, std::vector<uint8_t> rgbaPixels)
			: m_VulkanContext(context), m_PixelWidth(width), m_PixelHeight(height), m_Pixels(std::move(rgbaPixels))
		{
		}
		~VulkanTexture()
		{
			destroy();
		}

		void init();
		void destroy();

		VkImageView getImageView() const { return m_ImageView; }
		VkSampler getSampler() const { return m_Sampler; }

	private:
		bool createCommandPool();
		bool createTextureImage();
		bool createTextureImageView();
		bool createTextureSampler();

		VulkanContext* m_VulkanContext;
		std::string m_FilePath;
		glm::vec4 m_SolidColor = glm::vec4(1.0f);
		uint32_t m_PixelWidth = 0;
		uint32_t m_PixelHeight = 0;
		std::vector<uint8_t> m_Pixels;

		VkCommandPool m_CommandPool = VK_NULL_HANDLE;
		VkImage m_Image = VK_NULL_HANDLE;
		VkDeviceMemory m_ImageMemory = VK_NULL_HANDLE;
		VkImageView m_ImageView = VK_NULL_HANDLE;
		VkSampler m_Sampler = VK_NULL_HANDLE;
	};

}

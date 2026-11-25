#include "ctpch.h"
#include "VulkanTexture.h"
#include "Clutch/Platform/Vulkan/VulkanMemoryUtils.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace Clutch {

	void VulkanTexture::init()
	{
		if (!createCommandPool())
		{
			CT_ERROR("Failed to create texture Command Pool");
			return;
		}
		if (!createTextureImage())
		{
			CT_ERROR("Failed to create Texture Image");
			return;
		}
		if (!createTextureImageView())
		{
			CT_ERROR("Failed to create Texture Image View");
			return;
		}
		if (!createTextureSampler())
		{
			CT_ERROR("Failed to create Texture Sampler");
			return;
		}
	}

	void VulkanTexture::destroy()
	{
		if (m_Sampler != VK_NULL_HANDLE)
		{
			vkDestroySampler(m_VulkanContext->getDevice(), m_Sampler, nullptr);
			m_Sampler = VK_NULL_HANDLE;
		}
		if (m_ImageView != VK_NULL_HANDLE)
		{
			vkDestroyImageView(m_VulkanContext->getDevice(), m_ImageView, nullptr);
			m_ImageView = VK_NULL_HANDLE;
		}
		if (m_Image != VK_NULL_HANDLE)
		{
			vkDestroyImage(m_VulkanContext->getDevice(), m_Image, nullptr);
			m_Image = VK_NULL_HANDLE;
		}
		if (m_ImageMemory != VK_NULL_HANDLE)
		{
			vkFreeMemory(m_VulkanContext->getDevice(), m_ImageMemory, nullptr);
			m_ImageMemory = VK_NULL_HANDLE;
		}
		if (m_CommandPool != VK_NULL_HANDLE)
		{
			vkDestroyCommandPool(m_VulkanContext->getDevice(), m_CommandPool, nullptr);
			m_CommandPool = VK_NULL_HANDLE;
		}
	}

	bool VulkanTexture::createCommandPool()
	{
		VkCommandPoolCreateInfo poolInfo{
			.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
			.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
			.queueFamilyIndex = m_VulkanContext->getGraphicsIndex(),
		};

		if (vkCreateCommandPool(m_VulkanContext->getDevice(), &poolInfo, nullptr, &m_CommandPool) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create Command Pool");
			return false;
		}
		return true;
	}

	bool VulkanTexture::createTextureImage()
	{
		int texWidth, texHeight;
		stbi_uc* pixels = nullptr;
		uint8_t solidPixel[4];

		if (!m_FilePath.empty())
		{
			int texChannels;
			pixels = stbi_load(m_FilePath.c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
			if (!pixels)
			{
				CT_ERROR("Failed to load texture image: {0}", m_FilePath);
				return false;
			}
		}
		else if (!m_Pixels.empty() && m_Pixels.size() == static_cast<size_t>(m_PixelWidth) * m_PixelHeight * 4)
		{
			texWidth = static_cast<int>(m_PixelWidth);
			texHeight = static_cast<int>(m_PixelHeight);
		}
		else
		{
			texWidth = 1;
			texHeight = 1;
			solidPixel[0] = static_cast<uint8_t>(m_SolidColor.r * 255.0f);
			solidPixel[1] = static_cast<uint8_t>(m_SolidColor.g * 255.0f);
			solidPixel[2] = static_cast<uint8_t>(m_SolidColor.b * 255.0f);
			solidPixel[3] = static_cast<uint8_t>(m_SolidColor.a * 255.0f);
		}

		VkDeviceSize imageSize = static_cast<VkDeviceSize>(texWidth) * texHeight * 4;
		const void* pixelData = pixels ? static_cast<const void*>(pixels)
			: (texWidth > 1 || texHeight > 1) ? static_cast<const void*>(m_Pixels.data())
			: static_cast<const void*>(solidPixel);

		auto [stagingBuffer, stagingBufferMemory] = VulkanMemoryUtils::createBuffer(m_VulkanContext, imageSize,
			VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

		void* data;
		vkMapMemory(m_VulkanContext->getDevice(), stagingBufferMemory, 0, imageSize, 0, &data);
		memcpy(data, pixelData, static_cast<size_t>(imageSize));
		vkUnmapMemory(m_VulkanContext->getDevice(), stagingBufferMemory);

		if (pixels)
		{
			stbi_image_free(pixels);
		}

		std::tie(m_Image, m_ImageMemory) = VulkanMemoryUtils::createImage(m_VulkanContext,
			static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight),
			VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_TILING_OPTIMAL,
			VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

		VkCommandBuffer cmd = VulkanMemoryUtils::beginSingleTimeCommands(m_VulkanContext, m_CommandPool);
		if(cmd == VK_NULL_HANDLE)
		{
			CT_ERROR("Failed to begin single time commands for texture image");
			return false;
		}

		VulkanMemoryUtils::transitionImageLayout(cmd, m_Image,
			VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT,
			VK_ACCESS_2_NONE, VK_ACCESS_2_TRANSFER_WRITE_BIT,
			VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT);

		VulkanMemoryUtils::copyBufferToImage(cmd, stagingBuffer, m_Image,
			static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight));

		VulkanMemoryUtils::transitionImageLayout(cmd, m_Image,
			VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT,
			VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_ACCESS_2_SHADER_READ_BIT,
			VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);

		VulkanMemoryUtils::endSingleTimeCommands(m_VulkanContext, cmd, m_CommandPool);

		vkDestroyBuffer(m_VulkanContext->getDevice(), stagingBuffer, nullptr);
		vkFreeMemory(m_VulkanContext->getDevice(), stagingBufferMemory, nullptr);

		return true;
	}

	bool VulkanTexture::createTextureImageView()
	{
		m_ImageView = VulkanMemoryUtils::createImageView(m_VulkanContext, m_Image, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT);
		return m_ImageView != VK_NULL_HANDLE;
	}

	bool VulkanTexture::createTextureSampler()
	{
		VkSamplerCreateInfo samplerInfo{
			.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
			.magFilter = VK_FILTER_LINEAR,
			.minFilter = VK_FILTER_LINEAR,
			.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
			.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
			.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
			.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
			.anisotropyEnable = VK_FALSE,
			.compareEnable = VK_FALSE,
			.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
		};

		if (vkCreateSampler(m_VulkanContext->getDevice(), &samplerInfo, nullptr, &m_Sampler) != VK_SUCCESS)
		{
			CT_ERROR("Failed to create texture sampler");
			return false;
		}
		return true;
	}

}

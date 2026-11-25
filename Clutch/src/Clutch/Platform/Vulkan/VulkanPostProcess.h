#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanSwapchain.h"
#include "Clutch/Platform/Vulkan/VulkanPipeline.h"
#include "Clutch/Scene.h"

namespace Clutch {

	// The scene is drawn into an offscreen color + depth image instead of straight to the swapchain.
	// This pass then draws one full-screen triangle that copies it to the swapchain, applying
	// anti-aliasing on the way:
	//   FXAA      blur along detected edges (offscreen image = window size)
	//   SSAA Nx   offscreen image is N times the window size, each output pixel averages N x N samples
	class CLUTCH_API VulkanPostProcess
	{
	public:
		VulkanPostProcess(VulkanContext* context, VulkanSwapchain* swapchain, VulkanPipeline* pipeline)
			: m_VulkanContext(context), m_VulkanSwapchain(swapchain), m_Pipeline(pipeline)
		{
		}
		~VulkanPostProcess()
		{
			destroy();
		}

		void init();
		void destroy();

		// Call once per frame before recording. (Re)creates the offscreen images if the window size
		// or the supersampling factor changed. Waits for the GPU when it has to recreate them.
		void prepare(AntiAliasing mode);

		// Records the full-screen pass. Must be inside a rendering pass that targets the swapchain image.
		void render(VkCommandBuffer commandBuffer);

		VkImage getColorImage() const { return m_ColorImage; }
		VkImageView getColorImageView() const { return m_ColorImageView; }
		VkImage getDepthImage() const { return m_DepthImage; }
		VkImageView getDepthImageView() const { return m_DepthImageView; }
		// Size of the offscreen images (window size x supersampling factor)
		VkExtent2D getExtent() const { return m_Extent; }

		static uint32_t supersamplingScale(AntiAliasing mode);

	private:
		bool createSampler();
		bool createDescriptorSet();
		bool createTargets(VkExtent2D extent);
		void destroyTargets();
		void updateDescriptorSet();

		VulkanContext* m_VulkanContext;
		VulkanSwapchain* m_VulkanSwapchain;
		VulkanPipeline* m_Pipeline;

		AntiAliasing m_Mode = AntiAliasing::Off;
		VkExtent2D m_Extent = { 0, 0 };

		VkImage m_ColorImage = VK_NULL_HANDLE;
		VkDeviceMemory m_ColorImageMemory = VK_NULL_HANDLE;
		VkImageView m_ColorImageView = VK_NULL_HANDLE;
		VkImage m_DepthImage = VK_NULL_HANDLE;
		VkDeviceMemory m_DepthImageMemory = VK_NULL_HANDLE;
		VkImageView m_DepthImageView = VK_NULL_HANDLE;

		VkSampler m_Sampler = VK_NULL_HANDLE;
		VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
		VkDescriptorSet m_DescriptorSet = VK_NULL_HANDLE;
	};

}

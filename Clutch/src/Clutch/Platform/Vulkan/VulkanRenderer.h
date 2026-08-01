#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanSwapchain.h"
#include "Clutch/Platform/Vulkan/VulkanPipeline.h"

namespace Clutch {

	class CLUTCH_API VulkanRenderer
	{
	public:
		VulkanRenderer(VulkanContext* context, VulkanSwapchain* swapchain, VulkanPipeline* pipeline) : m_VulkanContext(context), m_VulkanSwapchain(swapchain), m_VulkanPipeline(pipeline)
		{
		}

		~VulkanRenderer()
		{
			destroy();
		}

		void Init();
		
		void destroy();

		void Render();

	private:
		bool CreateCommandPool();
		bool CreateCommandBuffer();
		void recordCommandBuffer(uint32_t imageIndex);
		void transitionImageLayout(uint32_t imageIndex,
			VkImageLayout oldLayout,
			VkImageLayout newLayout,
			VkAccessFlags2 srcAccessMask,
			VkAccessFlags2 dstAccessMask,
			VkPipelineStageFlags2 srcStageMask,
			VkPipelineStageFlags2 dstStageMask
		);
		bool createSyncObjects();

		VulkanContext* m_VulkanContext;
		VulkanSwapchain* m_VulkanSwapchain;
		VulkanPipeline* m_VulkanPipeline;
		VkCommandPool m_CommandPool;
		VkCommandBuffer m_CommandBuffer;
		VkSemaphore m_PresentCompleteSemaphore;
		VkSemaphore m_RenderFinishedSemaphore;
		VkFence m_DrawFence;
	};

}




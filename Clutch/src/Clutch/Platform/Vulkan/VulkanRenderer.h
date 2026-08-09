#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanSwapchain.h"
#include "Clutch/Platform/Vulkan/VulkanImGui.h"
#include "Clutch/Platform/Vulkan/VulkanPipeline.h"
#include "Clutch/Platform/Vulkan/VulkanBuffer.h"
#include "Clutch/Platform/Vulkan/VulkanUniformBuffer.h"
#include "Clutch/Platform/Vulkan/VulkanGridPass.h"

namespace Clutch {

	class CLUTCH_API VulkanRenderer
	{
	public:
		static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

		VulkanRenderer(VulkanContext* context, VulkanSwapchain* swapchain, VulkanImGui* ImGui, VulkanPipeline* pipeline, VulkanBuffer* buffer, VulkanUniformBuffer* uniformBuffer, VulkanGridPass* gridPass)
			: m_VulkanContext(context), m_VulkanSwapchain(swapchain), m_VulkanImGui(ImGui), m_VulkanPipeline(pipeline), m_VulkanBuffer(buffer), m_VulkanUniformBuffer(uniformBuffer), m_VulkanGridPass(gridPass)
		{
		}

		~VulkanRenderer()
		{
			destroy();
		}

		void Init();
		
		void destroy();

		void Render();

		VkCommandPool GetCommandPool() const { return m_CommandPool; }

	private:
		bool CreateCommandPool();
		bool CreateCommandBuffers();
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
		bool recreateSyncObjects();

		VulkanContext* m_VulkanContext;
		VulkanSwapchain* m_VulkanSwapchain;
		VulkanImGui* m_VulkanImGui;
		VulkanPipeline* m_VulkanPipeline;
		VulkanBuffer* m_VulkanBuffer;
		VulkanUniformBuffer* m_VulkanUniformBuffer;
		VulkanGridPass* m_VulkanGridPass;
		VkCommandPool m_CommandPool = VK_NULL_HANDLE;
		std::vector<VkCommandBuffer> m_CommandBuffers;
		std::vector<VkSemaphore> m_PresentCompleteSemaphores;
		std::vector<VkSemaphore> m_RenderFinishedSemaphores;
		std::vector<VkFence> m_InFlightFences;
		uint32_t m_CurrentFrame = 0;
	};

}




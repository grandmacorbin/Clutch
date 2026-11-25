#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanSwapchain.h"
#include "Clutch/Platform/Vulkan/VulkanImGui.h"
#include "Clutch/Platform/Vulkan/VulkanPipeline.h"
#include "Clutch/Scene.h"
#include "Clutch/Platform/Vulkan/VulkanUniformBuffer.h"
#include "Clutch/Platform/Vulkan/VulkanGridPass.h"
#include "Clutch/Platform/Vulkan/VulkanShadowMap.h"
#include "Clutch/Platform/Vulkan/VulkanSkyboxPass.h"
#include "Clutch/Platform/Vulkan/VulkanTLAS.h"
#include "Clutch/Platform/Vulkan/VulkanPostProcess.h"

namespace Clutch {

	class CLUTCH_API VulkanRenderer
	{
	public:
		static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

		VulkanRenderer(VulkanContext* context, VulkanSwapchain* swapchain, VulkanImGui* ImGui, VulkanPipeline* pipeline, Scene* scene, VulkanUniformBuffer* uniformBuffer, VulkanGridPass* gridPass, VulkanShadowMap* shadowMap, VulkanSkyboxPass* skyboxPass, VulkanTLAS* tlas, VulkanPostProcess* postProcess)
			: m_VulkanContext(context), m_VulkanSwapchain(swapchain), m_VulkanImGui(ImGui), m_VulkanPipeline(pipeline), m_Scene(scene), m_VulkanUniformBuffer(uniformBuffer), m_VulkanGridPass(gridPass), m_VulkanShadowMap(shadowMap), m_VulkanSkyboxPass(skyboxPass), m_VulkanTLAS(tlas), m_VulkanPostProcess(postProcess)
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
		Scene* m_Scene;
		VulkanUniformBuffer* m_VulkanUniformBuffer;
		VulkanGridPass* m_VulkanGridPass;
		VulkanShadowMap* m_VulkanShadowMap;
		VulkanSkyboxPass* m_VulkanSkyboxPass;
		VulkanTLAS* m_VulkanTLAS;
		VulkanPostProcess* m_VulkanPostProcess;
		VkCommandPool m_CommandPool = VK_NULL_HANDLE;
		std::vector<VkCommandBuffer> m_CommandBuffers;
		std::vector<VkSemaphore> m_PresentCompleteSemaphores;
		std::vector<VkSemaphore> m_RenderFinishedSemaphores;
		std::vector<VkFence> m_InFlightFences;
		uint32_t m_CurrentFrame = 0;
	};

}




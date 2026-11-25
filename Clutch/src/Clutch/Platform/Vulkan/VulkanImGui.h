#pragma once
#include "Clutch/Core.h"
#include "GLFW/glfw3.h"
#include "volk.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_vulkan.h"
#include "Clutch/Camera.h"
#include "Clutch/Scene.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanSwapchain.h"
#include "Clutch/Platform/Vulkan/VulkanGridPass.h"

namespace Clutch {

	class CLUTCH_API VulkanImGui
	{
	public:
		VulkanImGui(VulkanContext* context, VulkanSwapchain* swapchain, GLFWwindow* window, Camera* camera, Scene* scene, VulkanGridPass* gridPass)
			: m_VulkanContext(context), m_VulkanSwapchain(swapchain), m_Window(window), m_Camera(camera), m_Scene(scene), m_VulkanGridPass(gridPass)
		{
		}
		~VulkanImGui()
		{
			destroy();
		}

		void init();

		void destroy();

		void newFrame();

		void render(VkCommandBuffer commandBuffer);

		bool wantsMouse() const;

		bool isUIVisible() const { return m_UIVisible; }
		void setUIVisible(bool visible) { m_UIVisible = visible; }

	private:
		bool m_UIVisible = true;
		static void checkVkResult(VkResult err);
		void drawInspector();

		GLFWwindow* m_Window;
		VulkanContext* m_VulkanContext;
		VulkanSwapchain* m_VulkanSwapchain;
		Camera* m_Camera;
		Scene* m_Scene;
		VulkanGridPass* m_VulkanGridPass;
	};

}



#pragma once
#include "Clutch/Window.h"

#include "volk.h"
#include "GLFW/glfw3.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanSwapchain.h"
#include "Clutch/Platform/Vulkan/VulkanImGui.h"
#include "Clutch/Platform/Vulkan/VulkanPipeline.h"
#include "Clutch/Platform/Vulkan/VulkanRenderer.h"
#include "Clutch/Platform/Vulkan/VulkanGridPass.h"
#include "Clutch/Platform/Vulkan/VulkanShadowMap.h"
#include "Clutch/Platform/Vulkan/VulkanSkyboxPass.h"
#include "Clutch/Scene.h"
#include "Clutch/Camera.h"
#include "Clutch/Platform/Vulkan/VulkanUniformBuffer.h"

namespace Clutch {

	class WindowsWindow : public Window
	{
	public:
		WindowsWindow(VulkanContext* context, const WindowProps& props);
		virtual ~WindowsWindow();

		void* GetNativeWindow() const override;
		Camera* GetCamera() const override;
		Scene* GetScene() const override;
		bool IsUICapturingMouse() const override { return m_VulkanImGui && m_VulkanImGui->wantsMouse(); }
		void SetGridVisible(bool visible) override { if (m_VulkanGridPass) m_VulkanGridPass->setEnabled(visible); }
		bool IsUIVisible() const override { return m_VulkanImGui && m_VulkanImGui->isUIVisible(); }
		void SetUIVisible(bool visible) override { if (m_VulkanImGui) m_VulkanImGui->setUIVisible(visible); }

		void OnUpdate() override;

		inline unsigned int GetWidth() const override { return m_Data.Width; }
		inline unsigned int GetHeight() const override { return m_Data.Height; }

		inline void SetEventCallback(const EventCallbackFn& callback) override { m_Data.EventCallback = callback; }
		void SetVSync(bool enabled) override;
		bool IsVSync() const override;
	private:
		virtual void Init(const WindowProps& props);
		virtual void Shutdown();
	private:
		GLFWwindow* m_Window;
		VulkanContext* m_VulkanContext;
		std::unique_ptr<VulkanSwapchain> m_VulkanSwapchain = nullptr;
		std::unique_ptr<VulkanImGui> m_VulkanImGui;
		std::unique_ptr<VulkanPipeline> m_VulkanPipeline;
		std::unique_ptr<VulkanPipeline> m_VulkanGridPipeline;
		std::unique_ptr<VulkanPipeline> m_VulkanShadowPipeline;
		std::unique_ptr<VulkanPipeline> m_VulkanSkyboxPipeline;
		std::unique_ptr<Scene> m_Scene;
		std::unique_ptr<Camera> m_Camera;
		std::unique_ptr <VulkanUniformBuffer> m_VulkanUniformBuffer;
		std::unique_ptr<VulkanGridPass> m_VulkanGridPass;
		std::unique_ptr<VulkanShadowMap> m_VulkanShadowMap;
		std::unique_ptr<VulkanSkyboxPass> m_VulkanSkyboxPass;
		std::unique_ptr<VulkanTLAS> m_VulkanTLAS;
		std::unique_ptr<VulkanPipeline> m_VulkanPostProcessPipeline;
		std::unique_ptr<VulkanPostProcess> m_VulkanPostProcess;
		std::unique_ptr<VulkanRenderer> m_VulkanRenderer;
		

		struct WindowData
		{
			std::string Title;
			unsigned int Width, Height;
			bool VSync;

			EventCallbackFn EventCallback;
		};

		WindowData m_Data;
	};

}



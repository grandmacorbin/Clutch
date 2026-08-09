#pragma once

#include "Clutch/Events/ApplicationEvent.h"
#include "Core.h"
#include "Events/Event.h"
#include "Clutch/LayerStack.h"

#include "Window.h"

namespace Clutch {
	class VulkanContext;
	class CLUTCH_API Application
	{
	public:
		Application();
		virtual ~Application();

		void Run();

		static Application& Get() { return *s_Instance; }

		Window& GetWindow() { return *m_Window; }

		void OnEvent(Event& e);

		void PushLayer(Layer* layer);
		void PushOverlay(Layer* overlay);
	private:
		static Application* s_Instance;
		std::unique_ptr<VulkanContext> m_VulkanContext = nullptr;
		bool OnWindowClose(WindowCloseEvent& e);
		std::unique_ptr<Window> m_Window;
		bool m_Running = true;
		LayerStack m_LayerStack;
	};

	// to be defined in client
	Application* CreateApplication();

}


#pragma once
#include "ctpch.h"

#include "Clutch/Core.h"
#include "Clutch/Camera.h"
#include "Clutch/Scene.h"
#include "Clutch/Events/Event.h"

namespace Clutch {
	class VulkanContext;
	struct WindowProps
	{
		std::string Title;
		unsigned int Width;
		unsigned int Height;

		WindowProps(const std::string& title = "Clutch Engine",
			unsigned int width = 1280,
			unsigned int height = 720)
			: Title(title), Width(width), Height(height) 
		{
		}
	};

	class CLUTCH_API Window
	{
	public:
		using EventCallbackFn = std::function<void(Event&)>;

		virtual ~Window() {};

		virtual void* GetNativeWindow() const = 0;
		virtual Camera* GetCamera() const = 0;
		virtual Scene* GetScene() const = 0;

		// True while the mouse is over (or dragging) an ImGui window, so clicks shouldn't reach the scene
		virtual bool IsUICapturingMouse() const = 0;

		// Shows/hides the editor ground grid (same as the "Show Grid" checkbox)
		virtual void SetGridVisible(bool visible) = 0;

		// Shows/hides all ImGui panels, e.g. for taking a clean screenshot
		virtual bool IsUIVisible() const = 0;
		virtual void SetUIVisible(bool visible) = 0;

		virtual void OnUpdate() = 0;

		virtual unsigned int GetWidth() const = 0;
		virtual unsigned int GetHeight() const = 0;

		virtual void SetEventCallback(const EventCallbackFn& callback) = 0;
		virtual void SetVSync(bool enabled) = 0;
		virtual bool IsVSync() const = 0;

		static Window* Create(VulkanContext* context, const WindowProps& props = WindowProps());
	};

}
	

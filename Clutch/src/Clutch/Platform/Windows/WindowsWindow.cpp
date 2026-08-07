#include "ctpch.h"
#include "WindowsWindow.h"

#include "Clutch/Events/ApplicationEvent.h"
#include "Clutch/Events/KeyEvent.h"
#include "Clutch/Events/MouseEvent.h"


namespace Clutch {

	Window* Window::Create(VulkanContext* context, const WindowProps& props)
	{
		return new WindowsWindow(context, props);
	}

	WindowsWindow::WindowsWindow(VulkanContext* context, const WindowProps& props)
	{
		m_VulkanContext = context;
		Init(props);
	}

	WindowsWindow::~WindowsWindow()
	{
		Shutdown();
	}

	void WindowsWindow::Init(const WindowProps& props)
	{
		m_Data.Title = props.Title;
		m_Data.Width = props.Width;
		m_Data.Height = props.Height;


		CT_CORE_INFO("Creating window {0} ({1}, {2})", props.Title, props.Width, props.Height);

		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

		m_Window = glfwCreateWindow((int)props.Width, (int)props.Height, m_Data.Title.c_str(), nullptr, nullptr);
		m_VulkanSwapchain = std::make_unique<VulkanSwapchain>(m_VulkanContext, m_Window);
		m_VulkanSwapchain->init();

		m_VulkanPipeline = std::make_unique<VulkanPipeline>(m_VulkanContext, m_VulkanSwapchain.get());
		m_VulkanPipeline->Init();

		m_VulkanBuffer = std::make_unique<VulkanBuffer>(m_VulkanContext);
		m_VulkanBuffer->Init();

		m_Camera = std::make_unique<Camera>();
		m_Camera->setAspectRatio((float)props.Width / props.Height);

		m_VulkanUniformBuffer = std::make_unique<VulkanUniformBuffer>(m_VulkanContext, m_VulkanSwapchain.get(), m_VulkanPipeline.get(), m_Camera.get());
		m_VulkanUniformBuffer->init();


		glfwSetWindowUserPointer(m_Window, &m_Data);
		SetVSync(true);

		// Set GLFW callbacks
		
		glfwSetWindowSizeCallback(m_Window, [](GLFWwindow* window, int width, int height)
		{
			WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
			data.Width = width;
			data.Height = height;

			WindowResizeEvent event(width, height);
			data.EventCallback(event);
		});

		glfwSetWindowCloseCallback(m_Window, [](GLFWwindow* window)
		{
			WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
			WindowCloseEvent event;
			data.EventCallback(event);
		});

		glfwSetKeyCallback(m_Window, [](GLFWwindow* window, int key, int scancode, int action, int mods)
			{
				WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
				
				switch (action)
				{
					case GLFW_PRESS:
					{
						KeyPressedEvent event(key, 0);
						data.EventCallback(event);
						break;
					}
					case GLFW_RELEASE:
					{
						KeyReleasedEvent event(key);
						data.EventCallback(event);
						break;
					}
					case GLFW_REPEAT:
					{
						KeyPressedEvent event(key, 1);
						data.EventCallback(event);
						break;
					}
				}
			});

		glfwSetMouseButtonCallback(m_Window, [](GLFWwindow* window, int button, int action, int mods)
			{
				WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);

				switch (action)
				{
					case GLFW_PRESS:
					{
						MouseButtonPressedEvent event(button);
						data.EventCallback(event);
						break;
					}
					case GLFW_RELEASE:
					{
						MouseButtonReleasedEvent event(button);
						data.EventCallback(event);
						break;
					}
				}
			});

		glfwSetScrollCallback(m_Window, [](GLFWwindow* window, double xOffset, double yOffset)
			{
				WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);

				MouseScrolledEvent event((float)xOffset, (float)yOffset);
				data.EventCallback(event);
			});

		glfwSetCursorPosCallback(m_Window, [](GLFWwindow* window, double xPos, double yPos)
			{
				WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);

				MouseMovedEvent event((float)xPos, (float)yPos);
				data.EventCallback(event);
			});

		m_VulkanImGui = std::make_unique<VulkanImGui>(m_VulkanContext, m_VulkanSwapchain.get(), m_Window, m_Camera.get());
		m_VulkanImGui->init();

		m_VulkanRenderer = std::make_unique<VulkanRenderer>(m_VulkanContext, m_VulkanSwapchain.get(), m_VulkanImGui.get(), m_VulkanPipeline.get(), m_VulkanBuffer.get(), m_VulkanUniformBuffer.get());
		m_VulkanRenderer->Init();
	}

	void WindowsWindow::Shutdown()
	{
		CT_INFO("Destroying Vulkan Renderer");
		m_VulkanRenderer.reset();

		CT_INFO("Destroying Vulkan Uniform Buffer");
		m_VulkanUniformBuffer.reset();

		CT_INFO("Destroying Vulkan Buffer");
		m_VulkanBuffer.reset();

		CT_INFO("Destroying Vulkan Pipeline");
		m_VulkanPipeline.reset();

		CT_INFO("Destroying Vulkan ImGui");
		m_VulkanImGui.reset();

		CT_INFO("Destroying Camera");
		m_Camera.reset();

		CT_INFO("Destroying Vulkan Swapchain");
		m_VulkanSwapchain.reset();

		CT_INFO("Destroying window {0} ({1}, {2})", m_Data.Title, m_Data.Width, m_Data.Height);
		glfwDestroyWindow(m_Window);
	}

	void WindowsWindow::OnUpdate()
	{
		glfwPollEvents();
		m_VulkanRenderer->Render();
	}

	void WindowsWindow::SetVSync(bool enabled)
	{
		m_Data.VSync = enabled;
	}

	bool WindowsWindow::IsVSync() const
	{
		return m_Data.VSync;
	}

}
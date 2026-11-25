#include "ctpch.h"
#include "WindowsWindow.h"
#include "Clutch/Events/ApplicationEvent.h"
#include "Clutch/Events/KeyEvent.h"
#include "Clutch/Platform/Vulkan/VulkanVertexInfo.h"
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

	void* WindowsWindow::GetNativeWindow() const
	{
		return (void*)m_Window;
	}

	Camera* WindowsWindow::GetCamera() const
	{
		return m_Camera.get();
	}

	Scene* WindowsWindow::GetScene() const
	{
		return m_Scene.get();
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

		auto attrArray = VulkanVertexInfo::getAttributeDescriptions();
		VulkanPipelineConfig objectConfig = {
			.shaderPath = "../Clutch/shaders/Shader.spv",
			.bindingDescription = VulkanVertexInfo::getBindingDescrption(),
			.attributeDescriptions = std::vector<VkVertexInputAttributeDescription>(attrArray.begin(), attrArray.end()),
			.hasVertexInput = true,
			.blendEnable = false,
			.cullMode = VK_CULL_MODE_NONE,
			.descriptorBindings = { 
				VkDescriptorSetLayoutBinding{
					.binding = 0,
					.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
					.descriptorCount = 1,
					.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT
				},
				VkDescriptorSetLayoutBinding{
					.binding = 1,
					.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
					.descriptorCount = 1,
					.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
				},
				VkDescriptorSetLayoutBinding{
					.binding = 2,
					.descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
					.descriptorCount = 1,
					.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
				},
				VkDescriptorSetLayoutBinding{
					.binding = 3,
					.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
					.descriptorCount = 1,
					.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
				},
				VkDescriptorSetLayoutBinding{
					.binding = 4,
					.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
					.descriptorCount = MAX_TEXTURES,
					.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
				},
			},
			.objectDescriptorBindings = {
				VkDescriptorSetLayoutBinding{
					.binding = 0,
					.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
					.descriptorCount = 1,
					.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
				},
			},
			.pushConstantSize = sizeof(glm::mat4) + sizeof(float) + sizeof(uint32_t) + sizeof(float),
			.pushConstantStageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT
		};
		m_VulkanPipeline = std::make_unique<VulkanPipeline>(m_VulkanContext, m_VulkanSwapchain.get(), objectConfig);
		m_VulkanPipeline->Init();

		VulkanPipelineConfig shadowConfig = {
			.shaderPath = "../Clutch/shaders/ShadowShader.spv",
			.bindingDescription = VulkanVertexInfo::getBindingDescrption(),
			.attributeDescriptions = std::vector<VkVertexInputAttributeDescription>(attrArray.begin(), attrArray.end()),
			.hasVertexInput = true,
			.hasColorAttachment = false,
			.blendEnable = false,
			.cullMode = VK_CULL_MODE_NONE,
			.depthFormatOverride = VK_FORMAT_D32_SFLOAT,
			.descriptorBindings = {
				VkDescriptorSetLayoutBinding {
					.binding = 0,
					.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
					.descriptorCount = 1,
					.stageFlags = VK_SHADER_STAGE_VERTEX_BIT
				}
			},
			.pushConstantSize = sizeof(glm::mat4),
		};

		m_VulkanShadowPipeline = std::make_unique<VulkanPipeline>(m_VulkanContext, m_VulkanSwapchain.get(), shadowConfig);
		m_VulkanShadowPipeline->Init();

		VulkanPipelineConfig gridConfig = {
			.shaderPath = "../Clutch/shaders/GridShader.spv",
			.hasVertexInput = false,
			.blendEnable = true,
			.cullMode = VK_CULL_MODE_NONE,
			.descriptorBindings = {
				VkDescriptorSetLayoutBinding {
					.binding = 0,
					.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
					.descriptorCount = 1,
					.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
				}
			},
			.pushConstantSize = 0
		};

		m_VulkanGridPipeline = std::make_unique<VulkanPipeline>(m_VulkanContext, m_VulkanSwapchain.get(), gridConfig);
		m_VulkanGridPipeline->Init();

		VulkanPipelineConfig skyboxConfig = {
			.shaderPath = "../Clutch/shaders/SkyboxShader.spv",
			.hasVertexInput = false,
			.blendEnable = false,
			.depthTestEnable = false,
			.depthWriteEnable = false,
			.cullMode = VK_CULL_MODE_NONE,
			.descriptorBindings = {
				VkDescriptorSetLayoutBinding {
					.binding = 0,
					.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
					.descriptorCount = 1,
					.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
				}
			},
			.pushConstantSize = 0
		};

		m_VulkanSkyboxPipeline = std::make_unique<VulkanPipeline>(m_VulkanContext, m_VulkanSwapchain.get(), skyboxConfig);
		m_VulkanSkyboxPipeline->Init();

		// Final full-screen pass: copies the offscreen scene image to the window with anti-aliasing
		VulkanPipelineConfig postProcessConfig = {
			.shaderPath = "../Clutch/shaders/PostProcess.spv",
			.hasVertexInput = false,
			.blendEnable = false,
			.depthTestEnable = false,
			.depthWriteEnable = false,
			.cullMode = VK_CULL_MODE_NONE,
			.descriptorBindings = {
				VkDescriptorSetLayoutBinding {
					.binding = 0,
					.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
					.descriptorCount = 1,
					.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
				}
			},
			.pushConstantSize = sizeof(int) * 2 + sizeof(float) * 2,
			.pushConstantStageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
		};
		m_VulkanPostProcessPipeline = std::make_unique<VulkanPipeline>(m_VulkanContext, m_VulkanSwapchain.get(), postProcessConfig);
		m_VulkanPostProcessPipeline->Init();

		m_VulkanPostProcess = std::make_unique<VulkanPostProcess>(m_VulkanContext, m_VulkanSwapchain.get(), m_VulkanPostProcessPipeline.get());
		m_VulkanPostProcess->init();

		m_Scene = std::make_unique<Scene>(m_VulkanContext, m_VulkanPipeline.get());

		m_Camera = std::make_unique<Camera>();
		m_Camera->setAspectRatio((float)props.Width / props.Height);
		m_Camera->setPosition(glm::vec3(0.0f, 2.0f, 3.0f));

		m_VulkanShadowMap = std::make_unique<VulkanShadowMap>(m_VulkanContext, m_VulkanShadowPipeline.get(), m_Scene.get(), m_Camera.get());
		m_VulkanShadowMap->init();

		m_VulkanSkyboxPass = std::make_unique<VulkanSkyboxPass>(m_VulkanContext, m_VulkanSkyboxPipeline.get(), m_Camera.get(), m_Scene.get());
		m_VulkanSkyboxPass->init();

		m_VulkanTLAS = std::make_unique<VulkanTLAS>(m_VulkanContext, m_Scene.get());
		m_VulkanTLAS->init();

		m_VulkanUniformBuffer = std::make_unique<VulkanUniformBuffer>(m_VulkanContext, m_VulkanSwapchain.get(), m_VulkanPipeline.get(), m_Camera.get(), m_Scene.get(), m_VulkanShadowMap.get(), m_VulkanTLAS.get());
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

		m_VulkanGridPass = std::make_unique<VulkanGridPass>(m_VulkanContext, m_VulkanGridPipeline.get(), m_Camera.get());
		m_VulkanGridPass->init();

		m_VulkanImGui = std::make_unique<VulkanImGui>(m_VulkanContext, m_VulkanSwapchain.get(), m_Window, m_Camera.get(), m_Scene.get(), m_VulkanGridPass.get());
		m_VulkanImGui->init();

		m_VulkanRenderer = std::make_unique<VulkanRenderer>(m_VulkanContext, m_VulkanSwapchain.get(), m_VulkanImGui.get(), m_VulkanPipeline.get(), m_Scene.get(), m_VulkanUniformBuffer.get(), m_VulkanGridPass.get(), m_VulkanShadowMap.get(), m_VulkanSkyboxPass.get(), m_VulkanTLAS.get(), m_VulkanPostProcess.get());
		m_VulkanRenderer->Init();
	}

	void WindowsWindow::Shutdown()
	{
		CT_INFO("Destroying Vulkan Renderer");
		m_VulkanRenderer.reset();

		CT_INFO("Destroying Post Process");
		m_VulkanPostProcess.reset();
		m_VulkanPostProcessPipeline.reset();

		CT_INFO("Destorying Vulkan Grid Pass");
		m_VulkanGridPass.reset();

		CT_INFO("Destroying Vulkan Skybox Pass");
		m_VulkanSkyboxPass.reset();

		CT_INFO("Destroying Vulkan Grid Pipeline");
		m_VulkanGridPipeline.reset();

		CT_INFO("Dstroying shadow Map");
		m_VulkanShadowMap.reset();

		CT_INFO("Destroying Vulkan Uniform Buffer");
		m_VulkanUniformBuffer.reset();

		CT_INFO("Destroying Vulkan TLAS");
		m_VulkanTLAS.reset();

		CT_INFO("Destroying Scene Buffer");
		m_Scene.reset();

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
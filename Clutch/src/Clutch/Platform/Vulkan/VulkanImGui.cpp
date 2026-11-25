#include "ctpch.h"
#include "VulkanImGui.h"
#include "glm/glm.hpp"
#include "glm/gtc/type_ptr.hpp"

namespace Clutch {

	void VulkanImGui::init()
	{
		ImGui::CreateContext();
		ImGui_ImplGlfw_InitForVulkan(m_Window, true);

		VkFormat colorFormat = m_VulkanSwapchain->getImageFormat();
		VkFormat depthFormat = m_VulkanSwapchain->getDepthFormat();

		VkPipelineRenderingCreateInfo renderingInfo{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
			.colorAttachmentCount = 1,
			.pColorAttachmentFormats = &colorFormat,
			.depthAttachmentFormat = depthFormat,
		};

		uint32_t imageCount = static_cast<uint32_t>(m_VulkanSwapchain->getImages().size());
		ImGui_ImplVulkan_InitInfo initInfo{
			.ApiVersion = m_VulkanContext->getApiVersion(),
			.Instance = m_VulkanContext->getInstance(),
			.PhysicalDevice = m_VulkanContext->getPhysicalDevice(),
			.Device = m_VulkanContext->getDevice(),
			.QueueFamily = m_VulkanContext->getGraphicsIndex(),
			.Queue = m_VulkanContext->getGraphicsQueue(),
			.MinImageCount = m_VulkanSwapchain->getMinImageCount(),
			.ImageCount = imageCount,
			.MSAASamples = VK_SAMPLE_COUNT_1_BIT,
			.DescriptorPoolSize = 64,
			.UseDynamicRendering = true,
			.PipelineRenderingCreateInfo = renderingInfo,
			.CheckVkResultFn = checkVkResult
		};

		if (!ImGui_ImplVulkan_Init(&initInfo))
		{
			CT_ERROR("Failed to init ImGui");
			return;
		}
		
	}

	void VulkanImGui::destroy()
	{
		vkDeviceWaitIdle(m_VulkanContext->getDevice());
		ImGui_ImplVulkan_Shutdown();
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();
	}

	void VulkanImGui::newFrame()
	{
		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		ImGuiIO& io = ImGui::GetIO();
		constexpr float panelWidth = 250.0f;

		ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
		ImGui::SetNextWindowSize(ImVec2(panelWidth, io.DisplaySize.y), ImGuiCond_Always);

		ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;

		
		ImGui::Begin("Debug", nullptr, flags);
		ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
		glm::vec3 pos = m_Camera->getPosition();
		if (ImGui::SliderFloat3("position", glm::value_ptr(pos), -10.0f, 10.0f))
			m_Camera->setPosition(pos);

		float yaw = m_Camera->getYaw();
		if (ImGui::SliderFloat("yaw", &yaw, -180.0f, 180.0f))
			m_Camera->setYaw(yaw);

		float pitch = m_Camera->getPitch();
		if (ImGui::SliderFloat("pitch", &pitch, -180.0f, 180.0f))
			m_Camera->setPitch(pitch);

		ImGui::Separator();
		ImGui::Text("Render");
		bool showGrid = m_VulkanGridPass->isEnabled();
		if (ImGui::Checkbox("Show Grid", &showGrid))
			m_VulkanGridPass->setEnabled(showGrid);

		bool rtShadows = m_Scene->getUseRayTracedShadows();
		if (ImGui::Checkbox("Ray Traced Shadows", &rtShadows))
			m_Scene->setUseRayTracedShadows(rtShadows);

		bool rtReflections = m_Scene->getUseRayTracedReflections();
		if (ImGui::Checkbox("Ray Traced Reflections", &rtReflections))
			m_Scene->setUseRayTracedReflections(rtReflections);

		ImGui::Separator();
		ImGui::Text("Materials");
		const auto& sceneObjects = m_Scene->getSceneObjects();
		if (!sceneObjects.empty())
		{
			static int selectedObject = 0;
			selectedObject = std::clamp(selectedObject, 0, static_cast<int>(sceneObjects.size()) - 1);
			ImGui::SliderInt("Object", &selectedObject, 0, static_cast<int>(sceneObjects.size()) - 1);

			Clutch::Material& material = sceneObjects[selectedObject]->getMaterial();
			ImGui::ColorEdit3("Base Color", glm::value_ptr(material.baseColor));
			ImGui::SliderFloat("Metallic", &material.metallic, 0.0f, 1.0f);
			ImGui::SliderFloat("Roughness", &material.roughness, 0.0f, 1.0f);
			ImGui::SliderFloat("Transmission", &material.transmission, 0.0f, 1.0f);
			ImGui::SliderFloat("IOR", &material.ior, 1.0f, 2.5f);
		}

		ImGui::Separator();
		ImGui::Text("Sky");
		glm::vec3 horizon = m_Scene->getHorizonColor();
		if (ImGui::ColorEdit3("Horizon", glm::value_ptr(horizon)))
			m_Scene->setSkyColors(horizon, m_Scene->getZenithColor());

		glm::vec3 zenith = m_Scene->getZenithColor();
		if (ImGui::ColorEdit3("Zenith", glm::value_ptr(zenith)))
			m_Scene->setSkyColors(m_Scene->getHorizonColor(), zenith);

		float starIntensity = m_Scene->getStarIntensity();
		if (ImGui::SliderFloat("Stars", &starIntensity, 0.0f, 2.0f))
			m_Scene->setStarIntensity(starIntensity);

		float starDensity = m_Scene->getStarDensity();
		if (ImGui::SliderFloat("Star Density", &starDensity, 20.0f, 500.0f))
			m_Scene->setStarDensity(starDensity);

		ImGui::Separator();
		ImGui::Text("Lights");
		int lightIndex = 0;
		for (const auto& light : m_Scene->getLights())
		{
			ImGui::PushID(lightIndex);
			ImGui::Text("Light %d (%s)", lightIndex, light->type == Clutch::lightType::directional ? "Directional" : "Point");

			if (light->type == Clutch::lightType::directional)
			{
				glm::vec3 dir = light->direction;
				if (ImGui::SliderFloat3("Direction", glm::value_ptr(dir), -1.0f, 1.0f))
					light->direction = glm::normalize(dir);
			}
			else
			{
				glm::vec3 lightPos = light->position;
				if (ImGui::SliderFloat3("Position", glm::value_ptr(lightPos), -10.0f, 10.0f))
					light->position = lightPos;
			}

			glm::vec3 color = light->color;
			if (ImGui::ColorEdit3("Color", glm::value_ptr(color)))
				light->color = color;

			ImGui::PopID();
			lightIndex++;
		}

		ImGui::End();

		ImGui::Render();
	}

	void VulkanImGui::render(VkCommandBuffer commandBuffer)
	{
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer);
	}

	void VulkanImGui::checkVkResult(VkResult err)
	{
		if (err != VK_SUCCESS)
		{
			CT_ERROR("ImGui Vulkan Error: VkResult = {0}", static_cast<int>(err));
		}
	}



}
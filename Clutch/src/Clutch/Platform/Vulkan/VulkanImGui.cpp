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

	bool VulkanImGui::wantsMouse() const
	{
		return ImGui::GetIO().WantCaptureMouse;
	}

	void VulkanImGui::newFrame()
	{
		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		// Hidden UI (H key): still run an empty ImGui frame so render() has valid draw data
		if (!m_UIVisible)
		{
			ImGui::Render();
			return;
		}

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

		// Anti-aliasing (SSAA traces every ray several times per pixel, so it costs 4x / 9x).
		// Label on its own line: the panel is too narrow for it next to the dropdown.
		ImGui::Text("Anti-aliasing");
		const char* aaModes[] = { "Off", "FXAA", "SSAA 2x (4 samples)", "SSAA 3x (9 samples)" };
		int aaMode = static_cast<int>(m_Scene->getAntiAliasing());
		ImGui::SetNextItemWidth(-1.0f);
		if (ImGui::Combo("##AntiAliasing", &aaMode, aaModes, IM_ARRAYSIZE(aaModes)))
			m_Scene->setAntiAliasing(static_cast<AntiAliasing>(aaMode));

		ImGui::Separator();
		ImGui::TextWrapped("Click an object to edit it. Drag to move, Shift+drag to move up/down, Esc to deselect, H to hide the UI.");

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

		drawInspector();

		ImGui::Render();
	}

	void VulkanImGui::drawInspector()
	{
		SceneObject* selected = m_Scene->getSelectedObject();
		if (!selected)
			return;

		// Docked to the right edge, mirroring the Debug panel on the left
		ImGuiIO& io = ImGui::GetIO();
		constexpr float inspectorWidth = 280.0f;
		ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - inspectorWidth, 0), ImGuiCond_Always);
		ImGui::SetNextWindowSize(ImVec2(inspectorWidth, 0), ImGuiCond_Always); // height 0 = fit contents

		bool open = true;
		ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
		ImGui::Begin("Inspector", &open, flags);

		if (!selected->getName().empty())
			ImGui::Text("%s", selected->getName().c_str());
		ImGui::Text("Object #%d%s", m_Scene->getSceneObjectIndex(selected), selected->isEmissive() ? " (emissive)" : "");

		bool visible = selected->isVisible();
		if (ImGui::Checkbox("Visible", &visible))
			selected->setVisible(visible);

		ImGui::SeparatorText("Transform");
		glm::vec3 position = selected->getPosition();
		if (ImGui::DragFloat3("Position", glm::value_ptr(position), 0.05f))
			selected->setPosition(position);

		glm::vec3 rotation = selected->getRotation();
		if (ImGui::DragFloat3("Rotation", glm::value_ptr(rotation), 1.0f, -360.0f, 360.0f, "%.1f deg"))
			selected->setRotation(rotation);

		glm::vec3 scale = selected->getScale();
		if (ImGui::DragFloat3("Scale", glm::value_ptr(scale), 0.01f, 0.001f, 100.0f))
			selected->setScale(glm::max(scale, glm::vec3(0.001f))); // zero scale can't be inverted for picking

		ImGui::SeparatorText("Material");
		Material& material = selected->getMaterial();
		ImGui::ColorEdit3("Base Color", glm::value_ptr(material.baseColor));
		ImGui::SliderFloat("Metallic", &material.metallic, 0.0f, 1.0f);
		ImGui::SliderFloat("Roughness", &material.roughness, 0.0f, 1.0f);
		ImGui::SliderFloat("Transmission", &material.transmission, 0.0f, 1.0f);
		ImGui::SliderFloat("IOR", &material.ior, 1.0f, 2.5f);

		ImGui::End();

		// The window's close button deselects
		if (!open)
			m_Scene->setSelectedObject(nullptr);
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
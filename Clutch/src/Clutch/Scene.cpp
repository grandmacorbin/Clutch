#include "ctpch.h"
#include "Scene.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanTexture.h"

namespace Clutch {

	Scene::Scene(VulkanContext* context, VulkanPipeline* pipeline)
		: m_VulkanContext(context), m_VulkanPipeline(pipeline),
		  m_DefaultTexture(std::make_unique<VulkanTexture>(context, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f)))
	{
		m_DefaultTexture->init();
	}

	Scene::~Scene() = default;

	SceneObject* Scene::addSceneObject(std::vector<Vertex> vertices, std::vector<uint32_t> indices, glm::mat4 transformMatrix, VulkanTexture* texture, bool isEmissive)
	{
		VulkanTexture* actualTexture = texture ? texture : m_DefaultTexture.get();
		m_SceneObjectList.push_back(std::make_unique<SceneObject>(m_VulkanContext, m_VulkanPipeline, std::move(vertices), std::move(indices), transformMatrix, actualTexture, isEmissive));
		SceneObject* object = m_SceneObjectList.back().get();

		// Remember which slot of the texture array this object uses (0 = default, also the fallback
		// for a texture the scene doesn't own)
		uint32_t textureIndex = 0;
		for (uint32_t i = 0; i < m_Textures.size(); i++)
		{
			if (m_Textures[i].get() == actualTexture)
			{
				textureIndex = i + 1;
				break;
			}
		}
		object->setTextureIndex(textureIndex);

		return object;
	}

	SceneObject* Scene::pick(const glm::vec3& origin, const glm::vec3& direction, float* outT) const
	{
		SceneObject* closestObject = nullptr;
		float closestT = std::numeric_limits<float>::max();
		for (const auto& object : m_SceneObjectList)
		{
			if (!object->isVisible() || !object->isPickable())
				continue;

			float t;
			if (object->intersectRay(origin, direction, t) && t < closestT)
			{
				closestT = t;
				closestObject = object.get();
			}
		}

		if (outT && closestObject)
			*outT = closestT;
		return closestObject;
	}

	int Scene::getSceneObjectIndex(const SceneObject* object) const
	{
		for (size_t i = 0; i < m_SceneObjectList.size(); i++)
		{
			if (m_SceneObjectList[i].get() == object)
				return static_cast<int>(i);
		}
		return -1;
	}

	VulkanTexture* Scene::getTexture(uint32_t index) const
	{
		if (index == 0 || index > m_Textures.size())
			return m_DefaultTexture.get();
		return m_Textures[index - 1].get();
	}

	VulkanTexture* Scene::loadTexture(const std::string& filepath)
	{
		auto texture = std::make_unique<VulkanTexture>(m_VulkanContext, filepath);
		texture->init();
		m_Textures.push_back(std::move(texture));
		return m_Textures.back().get();
	}

	VulkanTexture* Scene::createTexture(uint32_t width, uint32_t height, std::vector<uint8_t> rgbaPixels)
	{
		auto texture = std::make_unique<VulkanTexture>(m_VulkanContext, width, height, std::move(rgbaPixels));
		texture->init();
		m_Textures.push_back(std::move(texture));
		return m_Textures.back().get();
	}

	Light* Scene::addPointLight(glm::vec3 pos, glm::vec3 color)
	{
		auto light = std::make_unique<Light>(lightType::point, pos, glm::vec3(0.0f), color);
		m_Lights.push_back(std::move(light));
		return m_Lights.back().get();
	}

	Light* Scene::addDirectionalLight(glm::vec3 direction, glm::vec3 color)
	{
		auto light = std::make_unique<Light>(lightType::directional, glm::vec3(0.0f), direction, color);
		m_Lights.push_back(std::move(light));
		return m_Lights.back().get();
	}

	bool Scene::removeSceneObject(SceneObject* object)
	{
		auto it = std::remove_if(m_SceneObjectList.begin(), m_SceneObjectList.end(),
				[object](const std::unique_ptr<SceneObject>& obj) {return obj.get() == object; });

		if (it == m_SceneObjectList.end())
		{
			return false;
		}

		if (m_SelectedObject == object)
			m_SelectedObject = nullptr;

		m_SceneObjectList.erase(it, m_SceneObjectList.end());
		return true;
	}
	bool Scene::removeLight(Light* light)
	{
		auto it = std::remove_if(m_Lights.begin(), m_Lights.end(),
			[light](const std::unique_ptr<Light>& l) { return l.get() == light; });
		if (it == m_Lights.end())
		{
			CT_WARN("Coulnt Find light in Scene");
			return false;
		}

		m_Lights.erase(it, m_Lights.end());
		return true;
	}
}


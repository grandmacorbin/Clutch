#include "ctpch.h"
#include "Scene.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"

namespace Clutch {

	Scene::Scene(VulkanContext* context) : m_VulkanContext(context)
	{

	}

	SceneObject* Scene::addSceneObject(std::vector<Vertex> vertices, std::vector<uint32_t> indices, glm::mat4 transformMatrix)
	{
		m_SceneObjectList.push_back(std::move(std::make_unique<SceneObject>(m_VulkanContext, std::move(vertices), std::move(indices), transformMatrix)));
		return m_SceneObjectList.back().get();
	}

	bool Scene::removeSceneObject(SceneObject* object)
	{
		auto it = std::remove_if(m_SceneObjectList.begin(), m_SceneObjectList.end(),
				[object](const std::unique_ptr<SceneObject>& obj) {return obj.get() == object; });

		if (it == m_SceneObjectList.end())
		{
			return false;
		}

		m_SceneObjectList.erase(it, m_SceneObjectList.end());
		return true;
	}
}


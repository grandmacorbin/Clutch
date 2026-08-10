#pragma once
#include "Clutch/Core.h"
#include "Clutch/SceneObject.h"

namespace Clutch {
	class VulkanContext;
	class CLUTCH_API Scene
	{
	public:
		Scene(VulkanContext* context);
		~Scene()
		{
		}

		Scene(const Scene&) = delete;
		Scene& operator=(const Scene&) = delete;
		Scene(Scene&&) = default;
		Scene& operator=(Scene&&) = default;

		SceneObject* addSceneObject(std::vector<Vertex> vertices, std::vector<uint32_t> indices, glm::mat4 transformMatrix);

		bool removeSceneObject(SceneObject* object);

		const std::vector<std::unique_ptr<SceneObject>>& getSceneObjects() const { return m_SceneObjectList; }

	private:
		VulkanContext* m_VulkanContext;
		std::vector<std::unique_ptr<SceneObject>> m_SceneObjectList;

	};

}



#pragma once
#include "Clutch/Core.h"
#include "Clutch/Light.h"
#include "Clutch/SceneObject.h"

namespace Clutch {
	class VulkanContext;
	class VulkanPipeline;
	class VulkanTexture;

	class CLUTCH_API Scene
	{
	public:
		Scene(VulkanContext* context, VulkanPipeline* pipeline);
		~Scene();

		Scene(const Scene&) = delete;
		Scene& operator=(const Scene&) = delete;
		Scene(Scene&&) = delete;
		Scene& operator=(Scene&&) = delete;

		SceneObject* addSceneObject(std::vector<Vertex> vertices, std::vector<uint32_t> indices, glm::mat4 transformMatrix, VulkanTexture* texture = nullptr);

		VulkanTexture* loadTexture(const std::string& filepath);

		Light* addPointLight(glm::vec3 pos, glm::vec3 color);
		Light* addDirectionalLight(glm::vec3 direction, glm::vec3 color);

		bool removeSceneObject(SceneObject* object);

		bool removeLight(Light* light);

		const std::vector<std::unique_ptr<SceneObject>>& getSceneObjects() const { return m_SceneObjectList; }
		const std::vector<std::unique_ptr<Light>>& getLights() const { return m_Lights; }

	private:
		VulkanContext* m_VulkanContext;
		VulkanPipeline* m_VulkanPipeline;
		std::unique_ptr<VulkanTexture> m_DefaultTexture;
		std::vector<std::unique_ptr<VulkanTexture>> m_Textures;
		std::vector<std::unique_ptr<SceneObject>> m_SceneObjectList;
		std::vector<std::unique_ptr<Light>> m_Lights;

	};

}



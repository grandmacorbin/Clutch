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

		SceneObject* addSceneObject(std::vector<Vertex> vertices, std::vector<uint32_t> indices, glm::mat4 transformMatrix, VulkanTexture* texture = nullptr, bool isEmissive = false);

		VulkanTexture* loadTexture(const std::string& filepath);

		// All textures in one list for the shader's texture array: index 0 is the default
		// white texture, index i + 1 is the i-th loaded texture.
		uint32_t getTextureCount() const { return static_cast<uint32_t>(m_Textures.size()) + 1; }
		VulkanTexture* getTexture(uint32_t index) const;

		Light* addPointLight(glm::vec3 pos, glm::vec3 color);
		Light* addDirectionalLight(glm::vec3 direction, glm::vec3 color);

		bool removeSceneObject(SceneObject* object);

		bool removeLight(Light* light);

		const std::vector<std::unique_ptr<SceneObject>>& getSceneObjects() const { return m_SceneObjectList; }
		const std::vector<std::unique_ptr<Light>>& getLights() const { return m_Lights; }

		void setSkyColors(glm::vec3 horizon, glm::vec3 zenith) { m_HorizonColor = horizon; m_ZenithColor = zenith; }
		glm::vec3 getHorizonColor() const { return m_HorizonColor; }
		glm::vec3 getZenithColor() const { return m_ZenithColor; }

		void setStarIntensity(float intensity) { m_StarIntensity = intensity; }
		float getStarIntensity() const { return m_StarIntensity; }
		void setStarDensity(float density) { m_StarDensity = density; }
		float getStarDensity() const { return m_StarDensity; }

		void setUseRayTracedShadows(bool enabled) { m_UseRayTracedShadows = enabled; }
		bool getUseRayTracedShadows() const { return m_UseRayTracedShadows; }

		void setUseRayTracedReflections(bool enabled) { m_UseRayTracedReflections = enabled; }
		bool getUseRayTracedReflections() const { return m_UseRayTracedReflections; }

	private:
		VulkanContext* m_VulkanContext;
		VulkanPipeline* m_VulkanPipeline;
		std::unique_ptr<VulkanTexture> m_DefaultTexture;
		std::vector<std::unique_ptr<VulkanTexture>> m_Textures;
		std::vector<std::unique_ptr<SceneObject>> m_SceneObjectList;
		std::vector<std::unique_ptr<Light>> m_Lights;
		glm::vec3 m_HorizonColor = glm::vec3(0.8f, 0.85f, 0.9f);
		glm::vec3 m_ZenithColor = glm::vec3(0.2f, 0.4f, 0.8f);
		float m_StarIntensity = 0.0f;
		float m_StarDensity = 180.0f;
		bool m_UseRayTracedShadows = true;
		bool m_UseRayTracedReflections = true;

	};

}



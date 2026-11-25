#pragma once
#include "Clutch/Core.h"
#include "Clutch/Light.h"
#include "Clutch/SceneObject.h"

namespace Clutch {
	class VulkanContext;

	// Anti-aliasing applied by the post-process pass (see VulkanPostProcess)
	enum class AntiAliasing : int
	{
		Off = 0,
		FXAA = 1,   // cheap edge blur on the final image
		SSAA2x = 2, // render at 2x width/height, average 4 samples per pixel
		SSAA3x = 3, // render at 3x width/height, average 9 samples per pixel
	};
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
		// Texture from pixels generated in code (width * height RGBA8, top row first)
		VulkanTexture* createTexture(uint32_t width, uint32_t height, std::vector<uint8_t> rgbaPixels);

		// All textures in one list for the shader's texture array: index 0 is the default
		// white texture, index i + 1 is the i-th loaded texture.
		uint32_t getTextureCount() const { return static_cast<uint32_t>(m_Textures.size()) + 1; }
		VulkanTexture* getTexture(uint32_t index) const;

		Light* addPointLight(glm::vec3 pos, glm::vec3 color);
		Light* addDirectionalLight(glm::vec3 direction, glm::vec3 color);

		bool removeSceneObject(SceneObject* object);

		// Closest visible object hit by a world-space ray, or nullptr. outT is the hit distance along `direction`.
		SceneObject* pick(const glm::vec3& origin, const glm::vec3& direction, float* outT = nullptr) const;

		// The object the editor has selected (nullptr = nothing). Read by the renderer for the highlight
		// and by ImGui for the Inspector.
		SceneObject* getSelectedObject() const { return m_SelectedObject; }
		void setSelectedObject(SceneObject* object) { m_SelectedObject = object; }
		int getSceneObjectIndex(const SceneObject* object) const;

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

		AntiAliasing getAntiAliasing() const { return m_AntiAliasing; }
		void setAntiAliasing(AntiAliasing mode) { m_AntiAliasing = mode; }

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
		SceneObject* m_SelectedObject = nullptr;
		bool m_UseRayTracedReflections = true;
		AntiAliasing m_AntiAliasing = AntiAliasing::FXAA;

	};

}



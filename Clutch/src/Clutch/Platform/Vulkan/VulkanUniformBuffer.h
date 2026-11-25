#pragma once
#include "Clutch/Core.h"
#include "volk.h"
#include "Clutch/platform/Vulkan/VulkanSwapchain.h"
#include "Clutch/platform/Vulkan/VulkanBuffer.h"
#include "Clutch/Platform/Vulkan/VulkanPipeline.h"
#include "Clutch/Platform/Vulkan/VulkanShadowMap.h"
#include "Clutch/Platform/Vulkan/VulkanTLAS.h"
#include "Clutch/Camera.h"
#include "Clutch/Scene.h"

namespace Clutch {
	
	static constexpr int MAX_LIGHTS = 4;
	// Size of the texture array reflections sample from. Must match MAX_TEXTURES in Shader.slang.
	static constexpr uint32_t MAX_TEXTURES = 64;

	class VulkanRenderer;

	class CLUTCH_API VulkanUniformBuffer
	{
	public:
		VulkanUniformBuffer(VulkanContext* context, VulkanSwapchain* swapchain, VulkanPipeline* pipeline, Camera* camera, Scene* scene, VulkanShadowMap* shadowMap, VulkanTLAS* tlas)
			: m_VulkanContext(context), m_VulkanSwapchain(swapchain), m_VulkanPipeline(pipeline), m_Camera(camera), m_Scene(scene), m_ShadowMap(shadowMap), m_TLAS(tlas)
		{
		}
		~VulkanUniformBuffer()
		{
			destroy();
		}

		void init();

		void destroy();

		void updateUniformBuffers(uint32_t currentImage);

		std::vector<VkDescriptorSet> const getDescriptorSets() { return m_DescriptorSets; }

	private:
		
		struct UniformBufferObject {
			glm::mat4 view;
			glm::mat4 proj;
			glm::vec4 viewPos;
			glm::vec4 lightPosOrDir[MAX_LIGHTS];
			glm::vec4 lightColor[MAX_LIGHTS];
			glm::mat4 lightSpaceMatrix;
			glm::vec4 skyHorizon;
			glm::vec4 skyZenith;
			int lightCount;
			int useRayTracedShadows;
			int useRayTracedReflections;
		};

		bool createUniformBuffers();
		bool createDescriptorPool();
		bool createDescriptorSets();
		void writeTextureArray(uint32_t frame);

		VulkanContext* m_VulkanContext;
		VulkanSwapchain* m_VulkanSwapchain;
		VulkanPipeline* m_VulkanPipeline;
		Camera* m_Camera;
		Scene* m_Scene;
		VulkanShadowMap* m_ShadowMap;
		VulkanTLAS* m_TLAS;
		std::vector<VkBuffer> m_UniformBuffers;
		std::vector<VkDeviceMemory> m_UniformBuffersMemory;
		std::vector<void*> m_UniformBuffersMapped;
		VkDescriptorPool m_DescriptorPool;
		std::vector<VkDescriptorSet> m_DescriptorSets;
		std::vector<uint32_t> m_WrittenTextureCount; // per frame, how many scene textures are in its array
	};

}




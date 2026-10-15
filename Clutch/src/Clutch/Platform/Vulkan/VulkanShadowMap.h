#pragma once
#include "Clutch/Core.h"
#include "glm/glm.hpp"
#include "volk.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanPipeline.h"
#include "Clutch/Camera.h"
#include "Clutch/Scene.h"

namespace Clutch
{
	class VulkanShadowMap
	{
	public:
		static constexpr uint32_t SHADOW_MAP_SIZE = 4096;
		static constexpr float SHADOW_DISTANCE = 20.0f;

		VulkanShadowMap(VulkanContext* context, VulkanPipeline* pipeline, Scene* scene, Camera* camera)
			: m_VulkanContext(context), m_VulkanShadowPipeline(pipeline), m_Scene(scene), m_Camera(camera)
		{
		}
		~VulkanShadowMap()
		{
			destroy();
		}

		void init();

		void destroy();

		void update(uint32_t currentFrame);
		void render(VkCommandBuffer commandBuffer, uint32_t currentFrame);

		VkImageView getShadowMapImageView() const { return m_ShadowMapImageView; }
		VkSampler getShadowMapSampler() const { return m_ShadowMapSampler; }
		const glm::mat4& getLightSpaceMatrix() const { return m_LightSpaceMatrix; }

	private:
		bool createShadowMapImage();
		bool createShadowMapSampler();
		bool createUniformBuffers();
		bool createDescriptorPool();
		bool createDescriptorSets();

		struct ShadowMapUniformBufferObject
		{
			glm::mat4 lightSpaceMatrix;
		};

		VulkanContext* m_VulkanContext;
		VulkanPipeline* m_VulkanShadowPipeline;
		Scene* m_Scene;
		Camera* m_Camera;

		std::vector<VkBuffer> m_UniformBuffers;
		std::vector<VkDeviceMemory> m_UniformBuffersMemory;
		std::vector<void*> m_UniformBuffersMapped;
		VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
		std::vector<VkDescriptorSet> m_DescriptorSets;
		VkImage m_ShadowMapImage = VK_NULL_HANDLE;
		VkDeviceMemory m_ShadowMapImageMemory = VK_NULL_HANDLE;
		VkImageView m_ShadowMapImageView = VK_NULL_HANDLE;
		VkSampler m_ShadowMapSampler = VK_NULL_HANDLE;
		glm::mat4 m_LightSpaceMatrix = glm::mat4(1.0f);
	};
}




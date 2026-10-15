#pragma once
#include "Clutch/Core.h"
#include "glm/glm.hpp"
#include "volk.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanPipeline.h"
#include "Clutch/Camera.h"
#include "Clutch/Scene.h"

namespace Clutch {

	class CLUTCH_API VulkanSkyboxPass
	{
	public:
		VulkanSkyboxPass(VulkanContext* context, VulkanPipeline* pipeline, Camera* camera, Scene* scene)
			: m_VulkanContext(context), m_VulkanSkyboxPipeline(pipeline), m_Camera(camera), m_Scene(scene)
		{
		}
		~VulkanSkyboxPass()
		{
			destroy();
		}

		void init();
		void destroy();

		void update(uint32_t currentFrame);
		void render(VkCommandBuffer commandBuffer, uint32_t currentFrame);

	private:
		struct SkyboxUniformBufferObject
		{
			glm::mat4 invViewProj;
			glm::vec4 cameraPos;
			glm::vec4 horizonColor;
			glm::vec4 zenithColor;
			glm::vec4 starParams;
		};

		bool createUniformBuffers();
		bool createDescriptorPool();
		bool createDescriptorSets();

		VulkanContext* m_VulkanContext;
		VulkanPipeline* m_VulkanSkyboxPipeline;
		Camera* m_Camera;
		Scene* m_Scene;

		std::vector<VkBuffer> m_UniformBuffers;
		std::vector<VkDeviceMemory> m_UniformBuffersMemory;
		std::vector<void*> m_UniformBuffersMapped;
		VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
		std::vector<VkDescriptorSet> m_DescriptorSets;
	};

}

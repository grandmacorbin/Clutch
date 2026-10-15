#pragma once
#include "Clutch/Core.h"
#include "glm/glm.hpp"
#include "volk.h"
#include "Clutch/Platform/Vulkan/VulkanContext.h"
#include "Clutch/Platform/Vulkan/VulkanPipeline.h"
#include "Clutch/Camera.h"

namespace Clutch {

	class CLUTCH_API VulkanGridPass
	{
	public:
		VulkanGridPass(VulkanContext* context, VulkanPipeline* pipeline, Camera* camera)
			: m_VulkanContext(context), m_VulkanGridPipeline(pipeline), m_Camera(camera)
		{
		}
		~VulkanGridPass()
		{
			destroy();
		}

		void init();
		void destroy();

		void update(uint32_t currentFrame);
		void render(VkCommandBuffer commandBuffer, uint32_t currentFrame);

		bool isEnabled() const { return m_Enabled; }
		void setEnabled(bool enabled) { m_Enabled = enabled; }

	private:
		struct GridUniformBufferObject
		{
			glm::mat4 invViewProj;
			glm::mat4 viewProj;
			glm::vec4 cameraPos;
		};

		bool createUniformBuffers();
		bool createDescriptorPool();
		bool createDescriptorSets();

		VulkanContext* m_VulkanContext;
		VulkanPipeline* m_VulkanGridPipeline;
		Camera* m_Camera;
		bool m_Enabled = true;

		std::vector<VkBuffer> m_UniformBuffers;
		std::vector<VkDeviceMemory> m_UniformBuffersMemory;
		std::vector<void*> m_UniformBuffersMapped;
		VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
		std::vector<VkDescriptorSet> m_DescriptorSets;
	};

}



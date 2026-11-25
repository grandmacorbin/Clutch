#pragma once
#include "Clutch/Core.h"
#include <vector>
#include "volk.h"
#include "glm/glm.hpp"
#include "Clutch/Platform/Vulkan/VulkanContext.h"


namespace Clutch {
	
	class Scene;

	class CLUTCH_API VulkanTLAS
	{
	public:
		static constexpr uint32_t MAX_INSTANCES = 1024;

		// Instance masks: shadow rays in Shader.slang only test against OPAQUE_MASK,
		// so emissive objects (light gizmos) never shadow the scene.
		static constexpr uint8_t OPAQUE_MASK = 0x01;
		static constexpr uint8_t EMISSIVE_MASK = 0x02;
		// Glass gets its own mask so shadow rays can treat it as only partly blocking light
		static constexpr uint8_t GLASS_MASK = 0x04;

		// One entry per scene object, indexed by instanceCustomIndex (== object index).
		// Layout must match ObjectData in Shader.slang (std430).
		struct GPUObjectData
		{
			VkDeviceAddress vertexAddress;
			VkDeviceAddress indexAddress;
			glm::vec4 baseColor;
			float metallic;
			float roughness;
			float emissive;
			uint32_t textureIndex; // slot in the shader's texture array (see Scene::getTexture)
			float transmission;
			float ior;
			float pad0;
			float pad1;
		};
		static_assert(sizeof(GPUObjectData) == 64, "GPUObjectData must match the shader layout");

		VulkanTLAS(VulkanContext* context, Scene* scene)
			: m_VulkanContext(context), m_Scene(scene)
		{
		}

		~VulkanTLAS()
		{
			destroy();
		}

		VulkanTLAS(const VulkanTLAS&) = delete;
		VulkanTLAS& operator=(const VulkanTLAS&) = delete;

		void init();
		void destroy();

		bool build(VkCommandBuffer commandBuffer, uint32_t currentFrame);

		VkAccelerationStructureKHR getTLAS(uint32_t currentFrame) const 
		{ 
			return m_FrameResources[currentFrame].tlas; 
		}

		VkBuffer getObjectDataBuffer(uint32_t currentFrame) const
		{
			return m_FrameResources[currentFrame].objectDataBuffer;
		}


	private:
		struct FrameResources
		{
			VkAccelerationStructureKHR tlas = VK_NULL_HANDLE;
			VkBuffer tlasBuffer = VK_NULL_HANDLE;
			VkDeviceMemory tlasBufferMemory = VK_NULL_HANDLE;

			VkBuffer instanceBuffer = VK_NULL_HANDLE;
			VkDeviceMemory instanceBufferMemory = VK_NULL_HANDLE;
			VkAccelerationStructureInstanceKHR* instances = nullptr;
			VkDeviceAddress instanceBufferDeviceAddress = 0;

			VkBuffer scratchBuffer = VK_NULL_HANDLE;
			VkDeviceMemory scratchBufferMemory = VK_NULL_HANDLE;
			VkDeviceAddress scratchBufferDeviceAddress = 0;

			VkBuffer objectDataBuffer = VK_NULL_HANDLE;
			VkDeviceMemory objectDataBufferMemory = VK_NULL_HANDLE;
			GPUObjectData* objectData = nullptr;
		};

		bool createInstanceBuffers();
		bool createAccelerationStructures();
		bool createScratchBuffers();
		bool createObjectDataBuffers();

		VulkanContext* m_VulkanContext;
		Scene* m_Scene;

		std::vector<FrameResources> m_FrameResources;
		VkDeviceSize m_ScratchSize = 0;
		bool m_WarnedInstanceOverflow = false;
	};

}

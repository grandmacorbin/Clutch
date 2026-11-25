#include "ctpch.h"
#include "Clutch/Platform/Vulkan/VulkanTLAS.h"
#include "Clutch/Platform/Vulkan/VulkanRenderer.h"
#include "Clutch/Platform/Vulkan/VulkanMemoryUtils.h"
#include "Clutch/Scene.h"
#include "Clutch/SceneObject.h"


namespace Clutch {
	void VulkanTLAS::init()
	{
		m_FrameResources.resize(VulkanRenderer::MAX_FRAMES_IN_FLIGHT);

		if (!createInstanceBuffers())
		{
			CT_ERROR("Failed to create instance buffers for TLAS");
			return;
		}
		if (!createAccelerationStructures())
		{
			CT_ERROR("Failed to create TLAS");
			return;
		}
		if (!createScratchBuffers())
		{
			CT_ERROR("Failed to create scratch buffers for TLAS");
			return;
		}
		if (!createObjectDataBuffers())
		{
			CT_ERROR("Failed to create object data buffers");
			return;
		}
	}

	void VulkanTLAS::destroy()
	{
		for (auto& frameResource : m_FrameResources)
		{
			if (frameResource.tlas != VK_NULL_HANDLE)
			{
				vkDestroyAccelerationStructureKHR(m_VulkanContext->getDevice(), frameResource.tlas, nullptr);
				frameResource.tlas = VK_NULL_HANDLE;
			}
			if (frameResource.tlasBuffer != VK_NULL_HANDLE)
			{
				vkDestroyBuffer(m_VulkanContext->getDevice(), frameResource.tlasBuffer, nullptr);
				frameResource.tlasBuffer = VK_NULL_HANDLE;
			}
			if (frameResource.tlasBufferMemory != VK_NULL_HANDLE)
			{
				vkFreeMemory(m_VulkanContext->getDevice(), frameResource.tlasBufferMemory, nullptr);
				frameResource.tlasBufferMemory = VK_NULL_HANDLE;
			}
			if (frameResource.instanceBufferMemory != VK_NULL_HANDLE && frameResource.instances != nullptr)
			{
				vkUnmapMemory(m_VulkanContext->getDevice(), frameResource.instanceBufferMemory);
				frameResource.instances = nullptr;
			}
			if (frameResource.instanceBuffer != VK_NULL_HANDLE)
			{
				vkDestroyBuffer(m_VulkanContext->getDevice(), frameResource.instanceBuffer, nullptr);
				frameResource.instanceBuffer = VK_NULL_HANDLE;
			}
			if (frameResource.instanceBufferMemory != VK_NULL_HANDLE)
			{
				vkFreeMemory(m_VulkanContext->getDevice(), frameResource.instanceBufferMemory, nullptr);
				frameResource.instanceBufferMemory = VK_NULL_HANDLE;
			}
			if (frameResource.scratchBuffer != VK_NULL_HANDLE)
			{
				vkDestroyBuffer(m_VulkanContext->getDevice(), frameResource.scratchBuffer, nullptr);
				frameResource.scratchBuffer = VK_NULL_HANDLE;
			}
			if (frameResource.scratchBufferMemory != VK_NULL_HANDLE)
			{
				vkFreeMemory(m_VulkanContext->getDevice(), frameResource.scratchBufferMemory, nullptr);
				frameResource.scratchBufferMemory = VK_NULL_HANDLE;
			}
			if (frameResource.objectDataBufferMemory != VK_NULL_HANDLE && frameResource.objectData != nullptr)
			{
				vkUnmapMemory(m_VulkanContext->getDevice(), frameResource.objectDataBufferMemory);
				frameResource.objectData = nullptr;
			}
			if (frameResource.objectDataBuffer != VK_NULL_HANDLE)
			{
				vkDestroyBuffer(m_VulkanContext->getDevice(), frameResource.objectDataBuffer, nullptr);
				frameResource.objectDataBuffer = VK_NULL_HANDLE;
			}
			if (frameResource.objectDataBufferMemory != VK_NULL_HANDLE)
			{
				vkFreeMemory(m_VulkanContext->getDevice(), frameResource.objectDataBufferMemory, nullptr);
				frameResource.objectDataBufferMemory = VK_NULL_HANDLE;
			}
		}
	}

	bool VulkanTLAS::build(VkCommandBuffer commandBuffer, uint32_t currentFrame)
	{
		FrameResources& frame = m_FrameResources[currentFrame];
		if (frame.tlas == VK_NULL_HANDLE || frame.instances == nullptr || frame.objectData == nullptr)
			return false;

		// 1. Write one instance per scene object into this frame's mapped instance buffer.
		//    The fence for this frame was already waited on, so the GPU is done reading it.
		const auto& objects = m_Scene->getSceneObjects();
		uint32_t instanceCount = 0;
		for (uint32_t i = 0; i < objects.size(); i++)
		{
			if (i >= MAX_INSTANCES)
			{
				if (!m_WarnedInstanceOverflow)
				{
					CT_WARN("Scene has more than {0} objects, extra objects will not cast ray traced shadows", MAX_INSTANCES);
					m_WarnedInstanceOverflow = true;
				}
				break;
			}

			const SceneObject* object = objects[i].get();

			// Geometry + material for this object, so shaders can shade whatever a ray hits
			const Material& material = object->getMaterial();
			frame.objectData[i] = GPUObjectData{
				.vertexAddress = object->getVertexBufferAddress(),
				.indexAddress = object->getIndexBufferAddress(),
				.baseColor = glm::vec4(material.baseColor, 1.0f),
				.metallic = material.metallic,
				.roughness = material.roughness,
				.emissive = object->isEmissive() ? 1.0f : 0.0f,
				.textureIndex = object->getTextureIndex(),
				.transmission = material.transmission,
				.ior = material.ior,
			};

			VkDeviceAddress blasAddress = object->getBLASDeviceAddress();
			if (blasAddress == 0 || !object->isVisible())
				continue;

			// glm is column-major (m[col][row]), VkTransformMatrixKHR is a row-major 3x4,
			// so transpose while copying and drop the bottom row (always 0,0,0,1).
			glm::mat4 m = object->getTransformMatrix();
			VkTransformMatrixKHR transform{};
			for (int row = 0; row < 3; row++)
				for (int col = 0; col < 4; col++)
					transform.matrix[row][col] = m[col][row];

			frame.instances[instanceCount] = VkAccelerationStructureInstanceKHR{
				.transform = transform,
				.instanceCustomIndex = i,
				// Emissive objects (light gizmos) go in a separate mask so shadow rays can skip them
				.mask = object->isEmissive() ? EMISSIVE_MASK
					: (material.transmission > 0.5f ? GLASS_MASK : OPAQUE_MASK),
				.instanceShaderBindingTableRecordOffset = 0,
				.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR,
				.accelerationStructureReference = blasAddress,
			};
			instanceCount++;
		}

		// 2. Build the TLAS from those instances.
		VkAccelerationStructureGeometryKHR geometry{
			.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR,
			.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR,
			.geometry = {.instances = {
				.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR,
				.arrayOfPointers = VK_FALSE,
				.data = {.deviceAddress = frame.instanceBufferDeviceAddress },
			}},
			.flags = VK_GEOMETRY_OPAQUE_BIT_KHR,
		};

		VkAccelerationStructureBuildGeometryInfoKHR buildInfo{
			.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR,
			.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,
			.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
			.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR,
			.dstAccelerationStructure = frame.tlas,
			.geometryCount = 1,
			.pGeometries = &geometry,
			.scratchData = {.deviceAddress = frame.scratchBufferDeviceAddress },
		};

		VkAccelerationStructureBuildRangeInfoKHR buildRange{
			.primitiveCount = instanceCount,
			.primitiveOffset = 0,
			.firstVertex = 0,
			.transformOffset = 0,
		};
		const VkAccelerationStructureBuildRangeInfoKHR* buildRangePtr = &buildRange;

		vkCmdBuildAccelerationStructuresKHR(commandBuffer, 1, &buildInfo, &buildRangePtr);

		// 3. Make the build finish before the fragment shader reads the TLAS.
		VkMemoryBarrier2 barrier{
			.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
			.srcStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
			.srcAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
			.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
			.dstAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR,
		};
		VkDependencyInfo dependencyInfo{
			.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
			.memoryBarrierCount = 1,
			.pMemoryBarriers = &barrier,
		};
		vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);

		return true;
	}

	bool VulkanTLAS::createInstanceBuffers()
	{
		VkDeviceSize bufferSize = sizeof(VkAccelerationStructureInstanceKHR) * MAX_INSTANCES;

		for (auto& frame : m_FrameResources)
		{
			// Host visible so the CPU can write instances every frame without a staging copy
			std::tie(frame.instanceBuffer, frame.instanceBufferMemory) = VulkanMemoryUtils::createBuffer(m_VulkanContext, bufferSize,
				VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
				VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
			if (frame.instanceBuffer == VK_NULL_HANDLE || frame.instanceBufferMemory == VK_NULL_HANDLE)
				return false;

			void* mapped = nullptr;
			if (vkMapMemory(m_VulkanContext->getDevice(), frame.instanceBufferMemory, 0, bufferSize, 0, &mapped) != VK_SUCCESS)
				return false;
			frame.instances = static_cast<VkAccelerationStructureInstanceKHR*>(mapped);

			frame.instanceBufferDeviceAddress = VulkanMemoryUtils::getBufferDeviceAddress(m_VulkanContext, frame.instanceBuffer);
		}
		return true;
	}

	bool VulkanTLAS::createAccelerationStructures()
	{
		// Size the TLAS for MAX_INSTANCES once, so its handle never changes and the
		// descriptor sets only need to be written once.
		VkAccelerationStructureGeometryKHR geometry{
			.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR,
			.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR,
			.geometry = {.instances = {
				.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR,
				.arrayOfPointers = VK_FALSE,
			}},
			.flags = VK_GEOMETRY_OPAQUE_BIT_KHR,
		};

		VkAccelerationStructureBuildGeometryInfoKHR buildInfo{
			.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR,
			.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,
			.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
			.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR,
			.geometryCount = 1,
			.pGeometries = &geometry,
		};

		uint32_t maxInstances = MAX_INSTANCES;
		VkAccelerationStructureBuildSizesInfoKHR sizeInfo{
			.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR,
		};
		vkGetAccelerationStructureBuildSizesKHR(m_VulkanContext->getDevice(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &buildInfo, &maxInstances, &sizeInfo);
		m_ScratchSize = sizeInfo.buildScratchSize;

		for (auto& frame : m_FrameResources)
		{
			std::tie(frame.tlasBuffer, frame.tlasBufferMemory) = VulkanMemoryUtils::createBuffer(m_VulkanContext, sizeInfo.accelerationStructureSize,
				VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
			if (frame.tlasBuffer == VK_NULL_HANDLE || frame.tlasBufferMemory == VK_NULL_HANDLE)
				return false;

			VkAccelerationStructureCreateInfoKHR createInfo{
				.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR,
				.buffer = frame.tlasBuffer,
				.size = sizeInfo.accelerationStructureSize,
				.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,
			};
			if (vkCreateAccelerationStructureKHR(m_VulkanContext->getDevice(), &createInfo, nullptr, &frame.tlas) != VK_SUCCESS)
				return false;
		}
		return true;
	}

	bool VulkanTLAS::createScratchBuffers()
	{
		VkPhysicalDeviceAccelerationStructurePropertiesKHR asProperties{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR,
		};
		VkPhysicalDeviceProperties2 properties2{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
			.pNext = &asProperties,
		};
		vkGetPhysicalDeviceProperties2(m_VulkanContext->getPhysicalDevice(), &properties2);
		VkDeviceSize alignment = asProperties.minAccelerationStructureScratchOffsetAlignment;

		for (auto& frame : m_FrameResources)
		{
			// Allocate a little extra so the address can be rounded up to the required alignment
			std::tie(frame.scratchBuffer, frame.scratchBufferMemory) = VulkanMemoryUtils::createBuffer(m_VulkanContext, m_ScratchSize + alignment,
				VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
			if (frame.scratchBuffer == VK_NULL_HANDLE || frame.scratchBufferMemory == VK_NULL_HANDLE)
				return false;

			VkDeviceAddress address = VulkanMemoryUtils::getBufferDeviceAddress(m_VulkanContext, frame.scratchBuffer);
			frame.scratchBufferDeviceAddress = (address + alignment - 1) & ~(alignment - 1);
		}
		return true;
	}

	bool VulkanTLAS::createObjectDataBuffers()
	{
		VkDeviceSize bufferSize = sizeof(GPUObjectData) * MAX_INSTANCES;

		for (auto& frame : m_FrameResources)
		{
			std::tie(frame.objectDataBuffer, frame.objectDataBufferMemory) = VulkanMemoryUtils::createBuffer(m_VulkanContext, bufferSize,
				VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
				VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
			if (frame.objectDataBuffer == VK_NULL_HANDLE || frame.objectDataBufferMemory == VK_NULL_HANDLE)
				return false;

			void* mapped = nullptr;
			if (vkMapMemory(m_VulkanContext->getDevice(), frame.objectDataBufferMemory, 0, bufferSize, 0, &mapped) != VK_SUCCESS)
				return false;
			memset(mapped, 0, bufferSize);
			frame.objectData = static_cast<GPUObjectData*>(mapped);
		}
		return true;
	}

}

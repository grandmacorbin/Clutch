#pragma once
#include "Clutch/Core.h"
#include "Clutch/Vertex.h"
#include "glm/glm.hpp"

struct VkDescriptorSet_T;
typedef VkDescriptorSet_T* VkDescriptorSet;

namespace Clutch {

	class VulkanContext;
	class VulkanBuffer;
	class VulkanPipeline;
	class VulkanTexture;
	class VulkanMaterial;

	class CLUTCH_API SceneObject
	{
	public:
		SceneObject(VulkanContext* context, VulkanPipeline* pipeline, std::vector<Vertex> vertices, std::vector<uint32_t> indices, glm::mat4 transformMatrix, VulkanTexture* texture);
		~SceneObject();

		const VulkanBuffer* getMesh() const { return m_ObjectMesh.get(); }
		glm::mat4 getTransformMatrix() const { return m_TransformMatrix; }
		VkDescriptorSet getMaterialDescriptorSet() const;

	private:
		std::unique_ptr<VulkanBuffer> m_ObjectMesh;
		glm::mat4 m_TransformMatrix;
		std::unique_ptr<VulkanMaterial> m_Material;
	};

}



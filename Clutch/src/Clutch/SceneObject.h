#pragma once
#include "Clutch/Core.h"
#include "Clutch/Vertex.h"
#include "Clutch/Material.h"
#include "glm/glm.hpp"


struct VkDescriptorSet_T;
typedef VkDescriptorSet_T* VkDescriptorSet;

namespace Clutch {

	class VulkanContext;
	class VulkanBuffer;
	class VulkanPipeline;
	class VulkanTexture;
	class VulkanMaterial;
	class VulkanBLAS;

	class CLUTCH_API SceneObject
	{
	public:
		SceneObject(VulkanContext* context, VulkanPipeline* pipeline, std::vector<Vertex> vertices, std::vector<uint32_t> indices, glm::mat4 transformMatrix, VulkanTexture* texture, bool isEmissive = false);
		~SceneObject();

		const VulkanBuffer* getMesh() const { return m_ObjectMesh.get(); }
		glm::mat4 getTransformMatrix() const { return m_TransformMatrix; }
		void setTransformMatrix(glm::mat4 transform) { m_TransformMatrix = transform; }
		bool isEmissive() const { return m_IsEmissive; }
		VkDescriptorSet getMaterialDescriptorSet() const;
		uint64_t getBLASDeviceAddress() const;
		uint64_t getVertexBufferAddress() const { return m_VertexBufferAddress; }
		uint64_t getIndexBufferAddress() const { return m_IndexBufferAddress; }

		uint32_t getTextureIndex() const { return m_TextureIndex; }
		void setTextureIndex(uint32_t index) { m_TextureIndex = index; }

		Material& getMaterial() { return m_MaterialProperties; }
		const Material& getMaterial() const { return m_MaterialProperties; }
		void setMaterial(const Material& material) { m_MaterialProperties = material; }

	private:
		std::unique_ptr<VulkanBuffer> m_ObjectMesh;
		std::unique_ptr<VulkanBLAS> m_BLAS;
		glm::mat4 m_TransformMatrix;
		bool m_IsEmissive;
		std::unique_ptr<VulkanMaterial> m_Material;
		Material m_MaterialProperties;
		uint64_t m_VertexBufferAddress = 0;
		uint64_t m_IndexBufferAddress = 0;
		uint32_t m_TextureIndex = 0;
	};

}



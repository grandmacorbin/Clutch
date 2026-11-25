#pragma once
#include "Clutch/Core.h"
#include "Clutch/Vertex.h"
#include "Clutch/Material.h"
#include "glm/glm.hpp"
#include <string>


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
		// Sets the whole matrix (what layers use for animation) and splits it into position/rotation/scale
		void setTransformMatrix(glm::mat4 transform);

		// Transform as separate parts, which is what the editor edits. Rotation is Euler angles in degrees.
		glm::vec3 getPosition() const { return m_Position; }
		glm::vec3 getRotation() const { return m_Rotation; }
		glm::vec3 getScale() const { return m_Scale; }
		void setPosition(glm::vec3 position) { m_Position = position; rebuildTransformMatrix(); }
		void setRotation(glm::vec3 rotationDegrees) { m_Rotation = rotationDegrees; rebuildTransformMatrix(); }
		void setScale(glm::vec3 scale) { m_Scale = scale; rebuildTransformMatrix(); }

		// Hidden objects are skipped by every pass (raster, shadow map, TLAS)
		bool isVisible() const { return m_Visible; }
		void setVisible(bool visible) { m_Visible = visible; }

		// Non-pickable objects (e.g. a floor) are ignored by mouse clicks, so clicking the ground deselects
		// Display name (e.g. the object's name in Blender), shown in the Inspector
		const std::string& getName() const { return m_Name; }
		void setName(const std::string& name) { m_Name = name; }

		bool isPickable() const { return m_Pickable; }
		void setPickable(bool pickable) { m_Pickable = pickable; }

		// Ray test against this object's triangles. Ray is in world space; the direction does not need
		// to be normalized. On a hit, outT is the distance along the ray in units of `direction`.
		bool intersectRay(const glm::vec3& origin, const glm::vec3& direction, float& outT) const;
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
		void rebuildTransformMatrix();

		std::unique_ptr<VulkanBuffer> m_ObjectMesh;
		std::unique_ptr<VulkanBLAS> m_BLAS;
		glm::mat4 m_TransformMatrix;
		glm::vec3 m_Position = glm::vec3(0.0f);
		glm::vec3 m_Rotation = glm::vec3(0.0f);
		glm::vec3 m_Scale = glm::vec3(1.0f);
		// Object-space bounding box, used to skip the triangle test for rays that miss it
		glm::vec3 m_BoundsMin = glm::vec3(0.0f);
		glm::vec3 m_BoundsMax = glm::vec3(0.0f);
		bool m_Visible = true;
		bool m_Pickable = true;
		std::string m_Name;
		bool m_IsEmissive;
		std::unique_ptr<VulkanMaterial> m_Material;
		Material m_MaterialProperties;
		uint64_t m_VertexBufferAddress = 0;
		uint64_t m_IndexBufferAddress = 0;
		uint32_t m_TextureIndex = 0;
	};

}



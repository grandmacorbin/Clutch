#pragma once
#include "Clutch/Core.h"
#include "Clutch/Vertex.h"
#include "glm/glm.hpp"


namespace Clutch {

	class VulkanContext;
	class VulkanBuffer;

	class CLUTCH_API SceneObject
	{
	public:
		SceneObject(VulkanContext* context, std::vector<Vertex> vertices, std::vector<uint32_t> indices, glm::mat4 transformMatrix);
		~SceneObject();

		const VulkanBuffer* getMesh() const { return m_ObjectMesh.get(); }
		glm::mat4 getTransformMatrix() const { return m_TransformMatrix; }

	private:
		std::unique_ptr<VulkanBuffer> m_ObjectMesh;
		glm::mat4 m_TransformMatrix;
	};

}



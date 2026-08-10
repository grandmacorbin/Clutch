#include "ctpch.h"
#include "SceneObject.h"
#include "Clutch/Platform/Vulkan/VulkanBuffer.h"

namespace Clutch {

	SceneObject::SceneObject(VulkanContext* context, std::vector<Vertex> vertices, std::vector<uint32_t> indices, glm::mat4 transformMatrix)
		: m_ObjectMesh(std::make_unique<VulkanBuffer>(context, vertices, indices)), m_TransformMatrix(transformMatrix)
	{
		m_ObjectMesh->Init();
	}

	SceneObject::~SceneObject() = default;

}
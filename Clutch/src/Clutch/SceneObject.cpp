#include "ctpch.h"
#include "SceneObject.h"
#include "Clutch/Platform/Vulkan/VulkanBuffer.h"
#include "Clutch/Platform/Vulkan/VulkanMaterial.h"

namespace Clutch {

	SceneObject::SceneObject(VulkanContext* context, VulkanPipeline* pipeline, std::vector<Vertex> vertices, std::vector<uint32_t> indices, glm::mat4 transformMatrix, VulkanTexture* texture, bool isEmissive)
		: m_ObjectMesh(std::make_unique<VulkanBuffer>(context, vertices, indices)), m_TransformMatrix(transformMatrix),
		  m_IsEmissive(isEmissive), m_Material(std::make_unique<VulkanMaterial>(context, pipeline, texture))
	{
		m_ObjectMesh->Init();
		m_Material->init();
	}

	SceneObject::~SceneObject() = default;

	VkDescriptorSet SceneObject::getMaterialDescriptorSet() const
	{
		return m_Material->getDescriptorSet();
	}


}
#include "ctpch.h"
#include "SceneObject.h"
#include "Clutch/Platform/Vulkan/VulkanBuffer.h"
#include "Clutch/Platform/Vulkan/VulkanBLAS.h"
#include "Clutch/Platform/Vulkan/VulkanMaterial.h"

namespace Clutch {

	SceneObject::SceneObject(VulkanContext* context, VulkanPipeline* pipeline, std::vector<Vertex> vertices, std::vector<uint32_t> indices, glm::mat4 transformMatrix, VulkanTexture* texture, bool isEmissive)
		: m_ObjectMesh(std::make_unique<VulkanBuffer>(context, vertices, indices)), m_TransformMatrix(transformMatrix),
		  m_IsEmissive(isEmissive), m_Material(std::make_unique<VulkanMaterial>(context, pipeline, texture))
	{
		m_ObjectMesh->Init();
		// Shaders read vertex/index data straight from these addresses when a reflection ray hits this object
		m_VertexBufferAddress = VulkanMemoryUtils::getBufferDeviceAddress(context, m_ObjectMesh->getVertexBuffer());
		m_IndexBufferAddress = VulkanMemoryUtils::getBufferDeviceAddress(context, m_ObjectMesh->getIndexBuffer());
		m_Material->init();
		m_BLAS = std::make_unique<VulkanBLAS>(context);
		m_BLAS->init(m_ObjectMesh.get());
		//std::cout << "SceneBLAS Device Address: " << m_BLAS->getBLASDeviceAddress() << std::endl;
	}

	SceneObject::~SceneObject() = default;

	VkDescriptorSet SceneObject::getMaterialDescriptorSet() const
	{
		return m_Material->getDescriptorSet();
	}


	uint64_t SceneObject::getBLASDeviceAddress() const
	{
		return m_BLAS->getBLASDeviceAddress();
	}
}
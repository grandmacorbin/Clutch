#include "ctpch.h"
#include "SceneObject.h"
#include "Clutch/Platform/Vulkan/VulkanBuffer.h"
#include "Clutch/Platform/Vulkan/VulkanBLAS.h"
#include "Clutch/Platform/Vulkan/VulkanMaterial.h"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/quaternion.hpp"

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
		setTransformMatrix(transformMatrix);

		m_BoundsMin = glm::vec3(std::numeric_limits<float>::max());
		m_BoundsMax = glm::vec3(std::numeric_limits<float>::lowest());
		for (const Vertex& vertex : m_ObjectMesh->getVertices())
		{
			m_BoundsMin = glm::min(m_BoundsMin, vertex.position);
			m_BoundsMax = glm::max(m_BoundsMax, vertex.position);
		}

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

	void SceneObject::setTransformMatrix(glm::mat4 transform)
	{
		m_TransformMatrix = transform;

		// Columns 0-2 are the rotated + scaled axes, column 3 is the translation
		m_Position = glm::vec3(transform[3]);
		m_Scale = glm::vec3(glm::length(glm::vec3(transform[0])), glm::length(glm::vec3(transform[1])), glm::length(glm::vec3(transform[2])));

		glm::mat3 rotation(
			glm::vec3(transform[0]) / m_Scale.x,
			glm::vec3(transform[1]) / m_Scale.y,
			glm::vec3(transform[2]) / m_Scale.z);
		m_Rotation = glm::degrees(glm::eulerAngles(glm::quat_cast(rotation)));
	}

	void SceneObject::rebuildTransformMatrix()
	{
		// Same Euler convention as glm::eulerAngles above, so the two round-trip
		glm::mat4 rotation = glm::mat4_cast(glm::quat(glm::radians(m_Rotation)));
		m_TransformMatrix = glm::translate(glm::mat4(1.0f), m_Position) * rotation * glm::scale(glm::mat4(1.0f), m_Scale);
	}

	bool SceneObject::intersectRay(const glm::vec3& origin, const glm::vec3& direction, float& outT) const
	{
		// Move the ray into object space instead of moving every vertex into world space.
		// The direction keeps its scale, so t means the same thing in both spaces.
		glm::mat4 worldToObject = glm::inverse(m_TransformMatrix);
		glm::vec3 o = glm::vec3(worldToObject * glm::vec4(origin, 1.0f));
		glm::vec3 d = glm::vec3(worldToObject * glm::vec4(direction, 0.0f));

		// Slab test against the bounding box
		glm::vec3 invD = 1.0f / d;
		glm::vec3 t0 = (m_BoundsMin - o) * invD;
		glm::vec3 t1 = (m_BoundsMax - o) * invD;
		glm::vec3 tNear = glm::min(t0, t1);
		glm::vec3 tFar = glm::max(t0, t1);
		float enter = glm::max(glm::max(tNear.x, tNear.y), tNear.z);
		float exit = glm::min(glm::min(tFar.x, tFar.y), tFar.z);
		if (exit < 0.0f || enter > exit)
			return false;

		// Moller-Trumbore against every triangle, keep the closest hit in front of the ray
		const std::vector<Vertex>& vertices = m_ObjectMesh->getVertices();
		const std::vector<uint32_t>& indices = m_ObjectMesh->getIndices();
		float closest = std::numeric_limits<float>::max();
		for (size_t i = 0; i + 2 < indices.size(); i += 3)
		{
			const glm::vec3& v0 = vertices[indices[i]].position;
			const glm::vec3& v1 = vertices[indices[i + 1]].position;
			const glm::vec3& v2 = vertices[indices[i + 2]].position;

			glm::vec3 edge1 = v1 - v0;
			glm::vec3 edge2 = v2 - v0;
			glm::vec3 p = glm::cross(d, edge2);
			float det = glm::dot(edge1, p);
			if (std::abs(det) < 1e-12f)
				continue; // ray parallel to the triangle

			float invDet = 1.0f / det;
			glm::vec3 s = o - v0;
			float u = glm::dot(s, p) * invDet;
			if (u < 0.0f || u > 1.0f)
				continue;

			glm::vec3 q = glm::cross(s, edge1);
			float v = glm::dot(d, q) * invDet;
			if (v < 0.0f || u + v > 1.0f)
				continue;

			float t = glm::dot(edge2, q) * invDet;
			if (t > 0.0f && t < closest)
				closest = t;
		}

		if (closest == std::numeric_limits<float>::max())
			return false;
		outT = closest;
		return true;
	}
}

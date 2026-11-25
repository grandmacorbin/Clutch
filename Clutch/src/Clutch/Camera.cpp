#include "ctpch.h"
#include "Camera.h"

namespace Clutch {

	static constexpr glm::vec3 WorldUp = glm::vec3(0.0f, 1.0f, 0.0f);

	void Camera::recalculateViewMatrix()
	{
		glm::vec3 front;
		front.x = cos(glm::radians(m_Yaw)) * cos(glm::radians(m_Pitch));
		front.y = sin(glm::radians(m_Pitch));
		front.z = sin(glm::radians(m_Yaw)) * cos(glm::radians(m_Pitch));
		front = glm::normalize(front);
		m_Front = front;
		m_Right = glm::normalize(glm::cross(m_Front, WorldUp));

		m_ViewMatrix = glm::lookAt(m_Position, m_Position + front, WorldUp);

		m_ViewProjectionMatrix = m_ProjMatrix * m_ViewMatrix;
	}

	void Camera::recalculateProjectionMatrix()
	{
		m_ProjMatrix = glm::perspective(glm::radians(m_Fov), m_AspectRatio, m_NearPlane, m_FarPlane);
		m_ProjMatrix[1][1] *= -1;

		m_ViewProjectionMatrix = m_ProjMatrix * m_ViewMatrix;
	}




	glm::vec3 Camera::getRayDirection(float mouseX, float mouseY, float viewportWidth, float viewportHeight) const
	{
		// Pixel -> NDC. The projection already flips Y for Vulkan, so the top of the window is NDC y = -1.
		float x = 2.0f * mouseX / viewportWidth - 1.0f;
		float y = 2.0f * mouseY / viewportHeight - 1.0f;

		// Un-project two points on that pixel's line of sight and take the direction between them
		glm::mat4 inverseViewProj = glm::inverse(m_ViewProjectionMatrix);
		glm::vec4 nearPoint = inverseViewProj * glm::vec4(x, y, 0.0f, 1.0f);
		glm::vec4 farPoint = inverseViewProj * glm::vec4(x, y, 1.0f, 1.0f);
		nearPoint /= nearPoint.w;
		farPoint /= farPoint.w;
		return glm::normalize(glm::vec3(farPoint - nearPoint));
	}

}

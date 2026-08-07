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




}
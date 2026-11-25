#pragma once
#include "Clutch/Core.h"
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"

namespace Clutch {

	class CLUTCH_API Camera
	{
	public:
		Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 3.0f),
			float yaw = -90.0f, float pitch = 0.0f,
			float fov = 45.0f, float aspectRatio = 16.0f / 9.0f,
			float nearPlane = 0.1f, float farPlane = 100.0f)
			: m_Position(position), m_Yaw(yaw), m_Pitch(pitch), 
			m_Fov(fov), m_AspectRatio(aspectRatio), 
			m_NearPlane(nearPlane), m_FarPlane(farPlane)
		{
			recalculateViewMatrix();
			recalculateProjectionMatrix();
		}
		~Camera()
		{
		}

		void setPosition(glm::vec3 position) { m_Position = position; recalculateViewMatrix(); }

		void setYaw(float yaw) { m_Yaw = yaw; recalculateViewMatrix(); }

		void setPitch(float pitch) { m_Pitch = glm::clamp(pitch, -89.0f, 89.0f); recalculateViewMatrix(); }

		void setAspectRatio(float aspectRatio) { m_AspectRatio = aspectRatio; recalculateProjectionMatrix(); }

		// Vertical field of view in degrees
		void setFov(float fovDegrees) { m_Fov = fovDegrees; recalculateProjectionMatrix(); }
		float getFov() const { return m_Fov; }

		const glm::vec3 getPosition() const { return m_Position; }

		const float getYaw() const { return m_Yaw; }

		const float getPitch() const { return m_Pitch; }

		const glm::vec3 getFront() const { return m_Front; }

		const glm::vec3 getRight() const { return m_Right; }

		const glm::vec3 getUp() const { return glm::vec3(0.0f, 1.0f, 0.0f); }

		const glm::mat4 getProjMatrix() const { return m_ProjMatrix; }

		const glm::mat4 getViewMatrix() const { return m_ViewMatrix; }

		const glm::mat4 getViewProjectionMatrix() const { return m_ViewProjectionMatrix; }

		// World-space direction (normalized) of the ray from the camera through a pixel.
		// mouseX/mouseY are in window pixels with (0, 0) at the top-left.
		glm::vec3 getRayDirection(float mouseX, float mouseY, float viewportWidth, float viewportHeight) const;

	private:
		void recalculateViewMatrix();
		void recalculateProjectionMatrix();

		glm::vec3 m_Position;
		float m_Yaw;
		float m_Pitch;

		float m_Fov;
		float m_AspectRatio;
		float m_NearPlane;
		float m_FarPlane;

		glm::vec3 m_Front;
		glm::vec3 m_Right;
		glm::mat4 m_ProjMatrix = glm::mat4(1.0f);
		glm::mat4 m_ViewMatrix = glm::mat4(1.0f);
		glm::mat4 m_ViewProjectionMatrix;
	};


}



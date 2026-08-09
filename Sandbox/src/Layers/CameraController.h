#pragma once
#include "glm/glm.hpp"
#include "Clutch.h"
#include "Clutch/Input.h"
#include "Clutch/KeyCodes.h"
#include "Clutch/Events/MouseEvent.h"
#include "Clutch/Camera.h"


	class CameraController : public Clutch::Layer
	{
	public:
		CameraController(Clutch::Camera* camera) : m_Camera(camera), Layer("Camera Controler")
		{
		}

		~CameraController()
		{
		}

		void OnAttach() override;
		void OnDetach() override;
		void OnUpdate(float deltaTime) override;
		void OnEvent(Clutch::Event& event) override;

	private:
		bool OnMouseButtonPressed(Clutch::MouseButtonPressedEvent& e);
		bool OnMouseButtonReleased(Clutch::MouseButtonReleasedEvent& e);
		bool OnMouseMoved(Clutch::MouseMovedEvent& e);

		bool m_IsDragging = false;
		bool m_FirstMouseMoveSinceDragStart = false;
		float m_LastMouseX = 0.0f;
		float m_LastMouseY = 0.0f;

		Clutch::Camera* m_Camera;
	};




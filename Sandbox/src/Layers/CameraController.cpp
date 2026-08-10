#include "CameraController.h"

void CameraController::OnAttach()
{

}

void CameraController::OnDetach()
{

}

void CameraController::OnUpdate(float deltaTime)
{
	float speed = 2.5f * deltaTime;
	glm::vec3 pos = m_Camera->getPosition();

	if (Clutch::Input::IsKeyPressed(Clutch::Key::W))
	{
		pos += m_Camera->getFront() * speed;
	}
	if (Clutch::Input::IsKeyPressed(Clutch::Key::A))
	{
		pos -= m_Camera->getRight() * speed;
	}
	if (Clutch::Input::IsKeyPressed(Clutch::Key::S))
	{
		pos -= m_Camera->getFront() * speed;
	}
	if (Clutch::Input::IsKeyPressed(Clutch::Key::D))
	{
		pos += m_Camera->getRight() * speed;
	}
	if (Clutch::Input::IsKeyPressed(Clutch::Key::SPACE))
	{
		pos += m_Camera->getUp() * speed;
	}
	if (Clutch::Input::IsKeyPressed(Clutch::Key::CTRL))
	{
		pos -= m_Camera->getUp() * speed;
	}

	m_Camera->setPosition(pos);
}

void CameraController::OnEvent(Clutch::Event& event)
{
	Clutch::EventDispatcher dispatcher(event);
	dispatcher.Dispatch<Clutch::MouseButtonPressedEvent>([this]
		(Clutch::MouseButtonPressedEvent& e) { return OnMouseButtonPressed(e); });
	dispatcher.Dispatch<Clutch::MouseButtonReleasedEvent>([this]
		(Clutch::MouseButtonReleasedEvent& e) { return OnMouseButtonReleased(e); });
	dispatcher.Dispatch<Clutch::MouseMovedEvent>([this]
		(Clutch::MouseMovedEvent& e) { return OnMouseMoved(e); });
}

bool CameraController::OnMouseButtonPressed(Clutch::MouseButtonPressedEvent& e)
{
	if (e.GetMouseButton() == Clutch::Mouse::ButtonRight)
	{
		m_IsDragging = true;
		m_FirstMouseMoveSinceDragStart = true;
		Clutch::Input::SetCursorDisable(true);
	}
	
	return false;
}

bool CameraController::OnMouseButtonReleased(Clutch::MouseButtonReleasedEvent& e)
{
	if (e.GetMouseButton() == Clutch::Mouse::ButtonRight)
	{
		m_IsDragging = false;
		Clutch::Input::SetCursorDisable(false);
	}
	
	return false;
}

bool CameraController::OnMouseMoved(Clutch::MouseMovedEvent& e)
{
	float x = e.GetX();
	float y = e.GetY();

	if (m_IsDragging)
	{
		if (m_FirstMouseMoveSinceDragStart)
		{
			m_LastMouseX = x;
			m_LastMouseY = y;
			m_FirstMouseMoveSinceDragStart = false;
		}

		float deltaX = x - m_LastMouseX;
		float deltaY = y - m_LastMouseY;

		float sensitivity = 0.1f;
		m_Camera->setYaw(m_Camera->getYaw() + deltaX * sensitivity);
		m_Camera->setPitch(m_Camera->getPitch() - deltaY * sensitivity);
	}

	m_LastMouseX = x;
	m_LastMouseY = y;
	return false;
}

#include "EditorLayer.h"

void EditorLayer::OnEvent(Clutch::Event& event)
{
	Clutch::EventDispatcher dispatcher(event);
	dispatcher.Dispatch<Clutch::MouseButtonPressedEvent>([this]
		(Clutch::MouseButtonPressedEvent& e) { return OnMouseButtonPressed(e); });
	dispatcher.Dispatch<Clutch::MouseButtonReleasedEvent>([this]
		(Clutch::MouseButtonReleasedEvent& e) { return OnMouseButtonReleased(e); });
	dispatcher.Dispatch<Clutch::MouseMovedEvent>([this]
		(Clutch::MouseMovedEvent& e) { return OnMouseMoved(e); });
	dispatcher.Dispatch<Clutch::KeyPressedEvent>([this]
		(Clutch::KeyPressedEvent& e) { return OnKeyPressed(e); });
}

void EditorLayer::getMouseRay(glm::vec3& origin, glm::vec3& direction) const
{
	Clutch::Window& window = Clutch::Application::Get().GetWindow();
	Clutch::Camera* camera = window.GetCamera();
	origin = camera->getPosition();
	direction = camera->getRayDirection(m_MouseX, m_MouseY,
		static_cast<float>(window.GetWidth()), static_cast<float>(window.GetHeight()));
}

bool EditorLayer::OnMouseButtonPressed(Clutch::MouseButtonPressedEvent& e)
{
	if (e.GetMouseButton() != Clutch::Mouse::ButtonLeft)
		return false;

	// Clicks on the ImGui panels are for the UI, not the scene
	Clutch::Window& window = Clutch::Application::Get().GetWindow();
	if (window.IsUICapturingMouse())
		return false;

	glm::vec3 origin, direction;
	getMouseRay(origin, direction);

	Clutch::Scene* scene = window.GetScene();
	float t = 0.0f;
	Clutch::SceneObject* hit = scene->pick(origin, direction, &t);
	scene->setSelectedObject(hit);

	if (hit)
	{
		// Remember the grab point so the object keeps the same offset from the cursor while dragging
		m_Dragging = true;
		m_DragVertical = Clutch::Input::IsKeyPressed(Clutch::Key::SHIFT);
		m_DragStartHit = origin + direction * t;
		m_DragStartPosition = hit->getPosition();
	}
	return false;
}

bool EditorLayer::OnMouseButtonReleased(Clutch::MouseButtonReleasedEvent& e)
{
	if (e.GetMouseButton() == Clutch::Mouse::ButtonLeft)
		m_Dragging = false;
	return false;
}

bool EditorLayer::OnMouseMoved(Clutch::MouseMovedEvent& e)
{
	m_MouseX = e.GetX();
	m_MouseY = e.GetY();
	if (m_Dragging)
		updateDrag();
	return false;
}

bool EditorLayer::OnKeyPressed(Clutch::KeyPressedEvent& e)
{
	// H: hide/show all UI panels (for screenshots). Ignore key repeat so holding H doesn't flicker.
	if (e.GetKeyCode() == Clutch::Key::H && e.GetRepeatCount() == 0)
	{
		Clutch::Window& window = Clutch::Application::Get().GetWindow();
		window.SetUIVisible(!window.IsUIVisible());
	}

	if (e.GetKeyCode() == Clutch::Key::ESCAPE)
	{
		Clutch::Application::Get().GetWindow().GetScene()->setSelectedObject(nullptr);
		m_Dragging = false;
	}
	return false;
}

void EditorLayer::updateDrag()
{
	Clutch::Window& window = Clutch::Application::Get().GetWindow();
	Clutch::SceneObject* selected = window.GetScene()->getSelectedObject();
	if (!selected)
	{
		m_Dragging = false;
		return;
	}

	glm::vec3 origin, direction;
	getMouseRay(origin, direction);

	// Both modes intersect the mouse ray with a plane through the grab point:
	//   horizontal: a flat plane at the grab height, the object follows the cursor across the ground
	//   vertical:   an upright plane facing the camera, only the height change is used
	glm::vec3 planeNormal;
	if (m_DragVertical)
	{
		glm::vec3 front = window.GetCamera()->getFront();
		planeNormal = glm::vec3(front.x, 0.0f, front.z);
		if (glm::length(planeNormal) < 1e-4f)
			return; // looking straight down, no sensible vertical plane
		planeNormal = glm::normalize(planeNormal);
	}
	else
	{
		planeNormal = glm::vec3(0.0f, 1.0f, 0.0f);
	}

	float denom = glm::dot(direction, planeNormal);
	if (std::abs(denom) < 1e-4f)
		return; // ray runs along the plane, the hit point would be at infinity

	float t = glm::dot(m_DragStartHit - origin, planeNormal) / denom;
	if (t < 0.0f || t > 1000.0f)
		return; // plane is behind the camera or absurdly far (cursor near the horizon)

	glm::vec3 point = origin + direction * t;
	glm::vec3 delta = point - m_DragStartHit;
	if (m_DragVertical)
		delta = glm::vec3(0.0f, delta.y, 0.0f);
	else
		delta.y = 0.0f;

	selected->setPosition(m_DragStartPosition + delta);
}

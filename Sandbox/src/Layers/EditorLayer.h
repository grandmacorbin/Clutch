#pragma once
#include "glm/glm.hpp"
#include "Clutch.h"
#include "Clutch/Input.h"
#include "Clutch/KeyCodes.h"
#include "Clutch/Events/MouseEvent.h"
#include "Clutch/Events/KeyEvent.h"
#include "Clutch/Camera.h"
#include "Clutch/Scene.h"

// Click an object to select it, drag to move it.
//   Left-click          select the object under the cursor (empty space deselects)
//   Left-drag           slide the object across the ground at its current height
//   Shift + left-drag   move the object straight up/down
//   Esc                 deselect
//   H                   hide/show all UI panels (clean screenshots)
// Everything else (transform numbers, material, visibility) is in the Inspector panel.
class EditorLayer : public Clutch::Layer
{
public:
	EditorLayer() : Layer("Editor") {}

	void OnEvent(Clutch::Event& event) override;

private:
	bool OnMouseButtonPressed(Clutch::MouseButtonPressedEvent& e);
	bool OnMouseButtonReleased(Clutch::MouseButtonReleasedEvent& e);
	bool OnMouseMoved(Clutch::MouseMovedEvent& e);
	bool OnKeyPressed(Clutch::KeyPressedEvent& e);

	// World-space ray from the camera through the current mouse position
	void getMouseRay(glm::vec3& origin, glm::vec3& direction) const;
	void updateDrag();

	float m_MouseX = 0.0f;
	float m_MouseY = 0.0f;

	bool m_Dragging = false;
	bool m_DragVertical = false;
	glm::vec3 m_DragStartHit = glm::vec3(0.0f);      // where the click ray first hit the object
	glm::vec3 m_DragStartPosition = glm::vec3(0.0f); // the object's position when the drag started
};

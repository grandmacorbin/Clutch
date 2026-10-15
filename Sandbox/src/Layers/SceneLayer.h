#pragma once
#include "Clutch.h"
#include "../OrbitingObject.h"

class SceneLayer : public Clutch::Layer
{
public:
	void OnAttach() override;
	void OnUpdate(float deltaTime) override;

private:
	std::vector<OrbitingObject> m_OrbitingObjects;
	float m_ElapsedTime = 0.0f;
};

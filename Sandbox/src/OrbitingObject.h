#pragma once
#include "Clutch.h"

struct OrbitingObject
{
	Clutch::SceneObject* object;
	glm::vec3 center;
	float radius;
	float speed;
	float phase;
	float height;
	float scale;
};

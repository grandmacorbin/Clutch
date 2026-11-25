#pragma once
#include "Clutch.h"

// The cover scene from "Ray Tracing in One Weekend": a field of small random spheres
// (diffuse, metal, "glass") around three large ones, lit mostly by the sky.
class WeekendLayer : public Clutch::Layer
{
public:
	void OnAttach() override;
};

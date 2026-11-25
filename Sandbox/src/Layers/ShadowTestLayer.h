#pragma once
#include "Clutch.h"

// Demo scene for ray traced shadows and reflections.
// Three colored point lights orbit a cluster of boxes and spheres. The shadow map only
// handles directional lights, so with "Ray Traced Shadows" off in the Debug panel these
// lights cast no shadows at all. Turn it on and every object casts three colored shadows.
class ShadowTestLayer : public Clutch::Layer
{
public:
	void OnAttach() override;
	void OnUpdate(float deltaTime) override;

private:
	struct OrbitingLight
	{
		Clutch::Light* light;
		Clutch::SceneObject* gizmo;
		float radius;
		float height;
		float speed;
		float phase;
	};

	std::vector<OrbitingLight> m_Lights;
	Clutch::SceneObject* m_BobbingSphere = nullptr;
	float m_ElapsedTime = 0.0f;
};

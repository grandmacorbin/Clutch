#include <Clutch.h>
#include "Clutch/Camera.h"
#include "Layers/CameraController.h"
#include "Layers/SceneLayer.h"
#include "Layers/GalaxyLayer.h"

class ExampleLayer : public Clutch::Layer
{
public:
	ExampleLayer()
		: Layer("Example")
	{
	}

	void OnUpdate(float deltaTime) override
	{
		CT_INFO("ExampleLayer::Update");
	}

	void OnEvent(Clutch::Event& event) override
	{
		CT_TRACE("{0}", event);
	}
};

class Sandbox : public Clutch::Application
{
public:
	Sandbox()
	{
		//PushLayer(new ExampleLayer());
		PushLayer(new GalaxyLayer());
		//PushLayer(new SceneLayer());
		PushLayer(new CameraController(GetWindow().GetCamera()));

	}

	~Sandbox()
	{

	}
};

Clutch::Application* Clutch::CreateApplication()
{
	return new Sandbox();
}

#include "Clutch/EntryPoint.h"
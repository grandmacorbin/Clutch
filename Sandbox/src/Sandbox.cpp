#include <Clutch.h>
#include "Clutch/Camera.h"
#include "Layers/CameraController.h"
#include "Layers/SceneLayer.h"
#include "Layers/GalaxyLayer.h"
#include "Layers/ShadowTestLayer.h"
#include "Layers/WeekendLayer.h"
#include "Layers/EditorLayer.h"
#include "Layers/ChessLayer.h"
#include "Layers/GltfSceneLayer.h"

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
		//PushLayer(new GalaxyLayer());
		//PushLayer(new ShadowTestLayer());
		//PushLayer(new WeekendLayer());
		//PushLayer(new ChessLayer());
		// Swap the path for your own Blender export (File > Export > glTF 2.0, .glb)
		PushLayer(new GltfSceneLayer("assets/scenes/test_scene.glb"));
		//PushLayer(new SceneLayer());
		PushLayer(new CameraController(GetWindow().GetCamera()));
		PushLayer(new EditorLayer());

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
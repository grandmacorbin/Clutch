#include <Clutch.h>

class ExampleLayer : public Clutch::Layer
{
public:
	ExampleLayer()
		: Layer("Example")
	{
	}

	void OnUpdate() override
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
		PushLayer(new ExampleLayer());
	}

	~Sandbox()
	{

	}
};

Clutch::Application* Clutch::CreateApplication()
{
	return new Sandbox();
}
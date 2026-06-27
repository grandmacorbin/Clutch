#include <Clutch.h>

class Sandbox : public Clutch::Application
{
public:
	Sandbox()
	{

	}

	~Sandbox()
	{

	}
};

Clutch::Application* Clutch::CreateApplication()
{
	return new Sandbox();
}
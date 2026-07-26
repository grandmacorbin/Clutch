#pragma once

#ifdef CT_PLATFORM_WINDOWS

extern Clutch::Application* Clutch::CreateApplication();

int main(int argc, char** argv)
{
	Clutch::Log::Init();
	CT_CORE_WARN("Initialized Log");
	int a = 5;
	CT_INFO("Hello Var={0}", a);

	auto app = Clutch::CreateApplication();
	app->Run();
	delete app;
}

#else
	#error Clutch only supports windows
#endif
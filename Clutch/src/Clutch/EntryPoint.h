#pragma once

#ifdef CT_PLATFORM_WINDOWS

extern Clutch::Application* Clutch::CreateApplication();

int main(int argc, char** argv)
{
	printf("Clutch Engine");
	auto app = Clutch::CreateApplication();
	app->Run();
	delete app;
}

#else
	#error Clutch only supports windows
#endif
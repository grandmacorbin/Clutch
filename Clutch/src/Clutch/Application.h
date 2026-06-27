#pragma once

#include "Core.h"

namespace Clutch {

	class CLUTCH_API Application
	{
		public:
		Application();
		virtual ~Application();

		void Run();
	};

	// to be defined in client
	Application* CreateApplication();

}


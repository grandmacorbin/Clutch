#pragma once


#ifdef CT_PLATFORM_WINDOWS
	#ifdef CT_BUILD_DLL
		#define CLUTCH_API __declspec(dllexport)
	#else
		#define CLUTCH_API __declspec(dllimport)
	#endif
#else
	#error Clutch only supports windows
#endif
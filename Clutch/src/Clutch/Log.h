#pragma once

#include "Core.h"
#include "spdlog/spdlog.h"
#include "spdlog/fmt/ostr.h"


namespace Clutch {

	class CLUTCH_API Log
	{
	public:
		static void Init();

		inline static std::shared_ptr<spdlog::logger>& GetCoreLogger() { return s_CoreLogger; }
		inline static std::shared_ptr<spdlog::logger>& GetClientLogger() { return s_ClientLogger; }

	private:
		static std::shared_ptr<spdlog::logger> s_CoreLogger;
		static std::shared_ptr<spdlog::logger> s_ClientLogger;
	};

}

// core log macros
#define CT_CORE_TRACE(...)    ::Clutch::Log::GetCoreLogger()->trace(__VA_ARGS__)
#define CT_CORE_INFO(...)     ::Clutch::Log::GetCoreLogger()->info(__VA_ARGS__)
#define CT_CORE_WARN(...)     ::Clutch::Log::GetCoreLogger()->warn(__VA_ARGS__)
#define CT_CORE_ERROR(...)    ::Clutch::Log::GetCoreLogger()->error(__VA_ARGS__)
#define CT_CORE_FATAL(...)    ::Clutch::Log::GetCoreLogger()->fatal(__VA_ARGS__)

// client log macros
#define CT_TRACE(...)         ::Clutch::Log::GetClientLogger()->trace(__VA_ARGS__)
#define CT_INFO(...)          ::Clutch::Log::GetClientLogger()->info(__VA_ARGS__)
#define CT_WARN(...)          ::Clutch::Log::GetClientLogger()->warn(__VA_ARGS__)
#define CT_ERROR(...)         ::Clutch::Log::GetClientLogger()->error(__VA_ARGS__)
#define CT_FATAL(...)         ::Clutch::Log::GetClientLogger()->fatal(__VA_ARGS__)







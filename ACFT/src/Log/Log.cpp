module;

#define SPDLOG_COMPILED_LIB
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <mutex>

module Log;

namespace ACFT
{
	namespace
	{
		std::once_flag initOnce;
	}

	void Logger::Init()
	{
		std::call_once(initOnce, []
		{
			spdlog::set_pattern("%^[%T] [%n] %v%$");
			acft_logger = spdlog::stdout_color_mt("AnotherCraft");
			gl_logger = spdlog::stdout_color_mt("OpenGL");
			spdlog::set_level(spdlog::level::trace);
		});
	}
}

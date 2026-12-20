module;

#define SPDLOG_COMPILED_LIB
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#include "Platform.h"
#include <cstdlib>

export module Log;

import <memory>;

namespace ACFT
{
	export enum LogPriority
	{
		trace = 0,
		info,
		warn,
		error,
		fatal
	};

	export class Logger
	{
	public:
		ACFT_API static void Init();

		ACFT_API inline static std::shared_ptr<spdlog::logger>& GetACFTLogger() { return acft_logger; }
		ACFT_API inline static std::shared_ptr<spdlog::logger>& GetGLLogger() {	return gl_logger; }

	private:
		inline static std::shared_ptr<spdlog::logger> acft_logger;
		inline static std::shared_ptr<spdlog::logger> gl_logger;
	};
}

export template<typename ...Args>
void ACFT_LOG_ERROR(spdlog::format_string_t<Args...> fmt, Args&&... args)
{
#if defined(ACFT_ENABLE_LOG)
	if (auto logger = ::ACFT::Logger::GetACFTLogger(); logger)
		logger->error(fmt, std::forward<Args>(args)...);
#endif
}

export template<typename ...Args>
void ACFT_LOG_WARN(spdlog::format_string_t<Args...> fmt, Args&&... args)
{
#if defined(ACFT_ENABLE_LOG)
	if (auto logger = ::ACFT::Logger::GetACFTLogger(); logger)
		logger->warn(fmt, std::forward<Args>(args)...);
#endif
}

export template<typename ...Args>
void ACFT_LOG_INFO(spdlog::format_string_t<Args...> fmt, Args&&... args)
{
#if defined(ACFT_ENABLE_LOG)
	if (auto logger = ::ACFT::Logger::GetACFTLogger(); logger)
		logger->info(fmt, std::forward<Args>(args)...);
#endif
}

export template<typename ...Args>
void ACFT_LOG_TRACE(spdlog::format_string_t<Args...> fmt, Args&&... args)
{
#if defined(ACFT_ENABLE_LOG)
	if (auto logger = ::ACFT::Logger::GetACFTLogger(); logger)
		logger->trace(fmt, std::forward<Args>(args)...);
#endif
}

// ERROR/WARN/INFO/TRACE never terminate and are safe no-ops before Logger::Init
// or when ACFT_ENABLE_LOG is not defined. FATAL is different: it is terminal in
// every build and cannot return to its caller.
export template<typename ...Args>
[[noreturn]] void ACFT_LOG_FATAL(spdlog::format_string_t<Args...> fmt, Args&&... args)
{
#if defined(ACFT_ENABLE_LOG)
	try
	{
		if (auto logger = ::ACFT::Logger::GetACFTLogger(); logger)
		{
			logger->critical(fmt, std::forward<Args>(args)...);
			logger->flush();
		}
	}
	catch (...)
	{
		// Logging must not turn a terminal failure into something the caller can continue.
	}
#else
	(void)fmt;
	((void)args, ...);
#endif
	std::exit(EXIT_FAILURE);
}

export template<typename ...Args>
void ACFT_GL_LOG_INFO(spdlog::format_string_t<Args...> fmt, Args&&... args)
{
#if defined(ACFT_ENABLE_LOG)
	if (auto logger = ::ACFT::Logger::GetGLLogger(); logger)
		logger->info(fmt, std::forward<Args>(args)...);
#endif
}

export template<typename ...Args>
void ACFT_GL_LOG_WARN(spdlog::format_string_t<Args...> fmt, Args&&... args)
{
#if defined(ACFT_ENABLE_LOG)
	if (auto logger = ::ACFT::Logger::GetGLLogger(); logger)
		logger->warn(fmt, std::forward<Args>(args)...);
#endif
}

export template<typename ...Args>
void ACFT_GL_LOG_ERROR(spdlog::format_string_t<Args...> fmt, Args&&... args)
{
#if defined(ACFT_ENABLE_LOG)
	if (auto logger = ::ACFT::Logger::GetGLLogger(); logger)
		logger->error(fmt, std::forward<Args>(args)...);
#endif
}

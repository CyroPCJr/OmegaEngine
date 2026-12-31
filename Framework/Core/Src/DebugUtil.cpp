#include "Precompiled.h"
#include "DebugUtil.h"

#include <cstdarg>
#include <cstdio>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#endif

Omega::Core::DebugLogEvent Omega::Core::OnDebugLog;

namespace
{
	void WriteDebugOutput(const char* message)
	{
#if defined(_WIN32)
		OutputDebugStringA(message);
#else
		std::fputs(message, stderr);
#endif
	}
}

void Omega::Core::DebugLog(const char* format, ...)
{
	char buffer[4096]{};

	va_list args;
	va_start(args, format);
	const int length = std::vsnprintf(buffer, std::size(buffer), format, args);
	va_end(args);

	WriteDebugOutput(buffer);
	if (length >= static_cast<int>(std::size(buffer)))
	{
		WriteDebugOutput("** message truncated **\n");
	}
	OnDebugLog(buffer);
}

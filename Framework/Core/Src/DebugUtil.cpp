#include "Precompiled.h"
#include "DebugUtil.h"

#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <mutex>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#endif

Omega::Core::DebugLogEvent Omega::Core::OnDebugLog;

namespace
{
	std::recursive_mutex sHandlersMutex; // a handler can also write a message
	std::mutex sLogFileMutex;
	std::ofstream sLogFile;

	void WriteDebugOutput(const char* message)
	{
#if defined(_WIN32)
		OutputDebugStringA(message);
#else
		std::fputs(message, stderr);
#endif
		const std::lock_guard lock(sLogFileMutex);
		if (sLogFile.is_open())
		{
			sLogFile << message << std::flush; // a crash does not lose the last messages
		}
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
	const std::lock_guard lock(sHandlersMutex);
	OnDebugLog(buffer);
}

bool Omega::Core::OpenLogFile(const std::filesystem::path& path)
{
	const std::lock_guard lock(sLogFileMutex);
	sLogFile.close();
	sLogFile.clear();
	sLogFile.open(path, std::ios::trunc);
	return sLogFile.is_open();
}

void Omega::Core::CloseLogFile()
{
	const std::lock_guard lock(sLogFileMutex);
	sLogFile.close();
}

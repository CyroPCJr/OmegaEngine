#pragma once

#include "EventHandler.h"
#include "TimeUtil.h"

#if !defined(_WIN32)
#include <csignal>
#endif

// Lets GCC and Clang check the arguments against the printf-style format
#if defined(__GNUC__) || defined(__clang__)
#define OMEGA_PRINTF_FORMAT(formatIndex, firstArg) __attribute__((format(printf, formatIndex, firstArg)))
#else
#define OMEGA_PRINTF_FORMAT(formatIndex, firstArg)
#endif

namespace Omega::Core
{
	// The handlers run one at a time, in the thread that wrote the message. Add and remove them outside of a ParallelFor.
	using DebugLogEvent = Event<const std::string&>;
	extern DebugLogEvent OnDebugLog;

	// Writes to the debugger output on Windows and to stderr on the other platforms,
	// then notifies OnDebugLog. Prefer the LOG macro, which adds the time and the end of the line.
	void DebugLog(const char* format, ...) OMEGA_PRINTF_FORMAT(1, 2);

	// Also writes the next messages to a file, until CloseLogFile. On Windows, this is how to read the log without a
	// debugger. Replaces the content of the file, and returns false if it cannot be written.
	bool OpenLogFile(const std::filesystem::path& path);
	void CloseLogFile();
}

// Expanded in place, so the debugger stops on the line of the failed assert
#if defined(_WIN32)
#define OMEGA_DEBUG_BREAK() __debugbreak()
#elif defined(__clang__)
#define OMEGA_DEBUG_BREAK() __builtin_debugtrap()
#else
#define OMEGA_DEBUG_BREAK() std::raise(SIGTRAP)
#endif

#define BEGIN_MACRO do {
#define END_MACRO } while (false)

// Works in debug and release builds, so do not use it for something that happens every frame
#define LOG(format, ...)\
	BEGIN_MACRO\
		Omega::Core::DebugLog("[%.3f]: " format "\n", Omega::Core::TimeUtil::GetTime() __VA_OPT__(,) __VA_ARGS__);\
	END_MACRO

#if defined(_DEBUG)
#define OMEGAASSERT(condition, format, ...)\
	BEGIN_MACRO\
		if (!(condition))\
		{\
			LOG("%s(%d) " format, __FILE__, __LINE__ __VA_OPT__(,) __VA_ARGS__);\
			OMEGA_DEBUG_BREAK();\
		}\
	END_MACRO
#else
#define OMEGAASSERT(condition, format, ...) do { (void)(sizeof(condition)); } while (false)
#endif

/*
Exemple how to use log
[0.000]: App -- Starting state: EditState
[0.000]: App -- Running ...
[0.000]: App -- Registering meta types ...
[0.000]: App -- Creating window ...
[0.049]: InputSystem -- Initializing...
[0.049]: InputSystem -- System initialized.
[0.050]: GraphicsSystem -- Initializing...
[0.171]: GraphicsSystem -- System initialized.
[0.172]: VertexShader -- Initializing from file: ../../Assets/Shaders/SimpleDraw.fx
[0.181]: PixelShader -- Initializing from file: ../../Assets/Shaders/SimpleDraw.fx
[0.296]: VertexShader -- Initializing from file: ../../Assets\Shaders\Texturing.fx
[0.301]: PixelShader -- Initializing from file: ../../Assets\Shaders\Texturing.fx
[0.355]: VertexShader -- Initializing from file: ../../Assets/Shaders/Terrain.fx
[0.361]: PixelShader -- Initializing from file: ../../Assets/Shaders/Terrain.fx
[2.005]: App -- Entering main loop ...

*/

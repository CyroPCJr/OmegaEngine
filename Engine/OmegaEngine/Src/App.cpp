#include "Precompiled.h"
#include "App.h"
#include "AppGraphics.h"
#include "MetaRegistration.h"

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_stdinc.h>

using namespace Omega;
using namespace Omega::Audio;
using namespace Omega::Core;
using namespace Omega::Input;

void App::ChangeState(std::string_view name)
{
	if (const auto& iter = mAppState.find(std::string(name));
		iter != mAppState.end())
	{
		mNextState = iter->second.get();
	}
}

void App::Run(const AppConfig& appConfig)
{
	// The paths of the assets start two levels above the executable, wherever it was called from
	if (const char* basePath = SDL_GetBasePath())
	{
		std::error_code error;
		std::filesystem::current_path(reinterpret_cast<const char8_t*>(basePath), error);
	}

	if (!appConfig.logFile.empty() && !OpenLogFile(appConfig.logFile))
	{
		LOG("App -- Failed to open the log file %s", appConfig.logFile.string().c_str());
	}

	LOG("App -- Running ...");

	LOG("App -- Registering meta types ...");
	Core::StaticMetaRegister();
	Math::StaticMetaRegister();
	Omega::StaticMetaRegister();

	JobSystem::StaticInitialize(appConfig.threadCount);

	// Setup our application window
	if (!mWindow.Initialize(appConfig.appName, appConfig.windowWidth, appConfig.windowHeight))
	{
		JobSystem::StaticTerminate();
		return;
	}

	// Initialize the input system
	Omega::Core::FpsHelper fpsCounter;
	InputSystem::StaticInitialize(mWindow);

	// Initialize the audio system. It also works without a sound device.
	if (!AudioSystem::StaticInitialize())
	{
		InputSystem::StaticTerminate();
		mWindow.Terminate();
		JobSystem::StaticTerminate();
		return;
	}

	// Initialize the graphics system
	if (!AppGraphics::Initialize(mWindow))
	{
		AudioSystem::StaticTerminate();
		InputSystem::StaticTerminate();
		mWindow.Terminate();
		JobSystem::StaticTerminate();
		return;
	}

#pragma region Initialize engine system
	//OnInit

	// Initialize the starting state
	mCurrentState = mAppState.begin()->second.get();
	mCurrentState->Initialize();

	// The tests set this variable to run the examples for a short time
	const char* frameLimit = SDL_getenv("OMEGA_EXIT_AFTER_FRAMES");
	int remainingFrames = frameLimit != nullptr ? SDL_atoi(frameLimit) : 0;

	mRunning = true;
	auto& inputSystem = InputSystem::Get()->get();

	while (mRunning)
	{
		mWindow.ProcessMessage();
		if (!mWindow.IsActive() || inputSystem.IsKeyPressed(KeyCode::ESCAPE))
		{
			Quit();
			continue;
		}

		if (mNextState)
		{
			mCurrentState->Terminate();
			mCurrentState = std::exchange(mNextState, nullptr);
			mCurrentState->Initialize();
		}

		inputSystem.Update();

		mCurrentState->Update(TimeUtil::GetDeltaTime());

		AppGraphics::BeginRender(fpsCounter);
		mCurrentState->Render();
		fpsCounter.Update();

		AppGraphics::BeginDebugUI();
		mCurrentState->DebugUI();
		AppGraphics::EndRender(fpsCounter, appConfig.showFps);

		if (remainingFrames > 0 && --remainingFrames == 0)
		{
			Quit();
		}

		//OnGameLoop
	}
	// OnCleanUp
#pragma endregion
	Terminate();

}

void App::Terminate()
{
	// Reverse order of initialization
	mCurrentState->Terminate();

	AppGraphics::Terminate();
	AudioSystem::StaticTerminate();
	InputSystem::StaticTerminate();
	mWindow.Terminate();
	JobSystem::StaticTerminate();
}

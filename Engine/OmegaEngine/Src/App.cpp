#include "Precompiled.h"
#include "App.h"
#include "AppGraphics.h"
#include "MetaRegistration.h"

#include <SDL3/SDL_filesystem.h>

using namespace Omega;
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
	LOG("App -- Running ...");

	LOG("App -- Registering meta types ...");
	Core::StaticMetaRegister();
	Math::StaticMetaRegister();
#if defined(OMEGA_HAS_RENDERER)
	Omega::StaticMetaRegister();
#endif

	// The paths of the assets start two levels above the executable, wherever it was called from
	if (const char* basePath = SDL_GetBasePath())
	{
		std::error_code error;
		std::filesystem::current_path(reinterpret_cast<const char8_t*>(basePath), error);
	}

	// Setup our application window
	if (!mWindow.Initialize(appConfig.appName, appConfig.windowWidth, appConfig.windowHeight))
	{
		return;
	}

	// Initialize the input system
	Omega::Core::FpsHelper fpsCounter;
	InputSystem::StaticInitialize(mWindow);

	// Initialize the graphics system
	if (!AppGraphics::Initialize(mWindow))
	{
		InputSystem::StaticTerminate();
		mWindow.Terminate();
		return;
	}

#pragma region Initialize engine system
	//OnInit

	// Initialize the starting state
	mCurrentState = mAppState.begin()->second.get();
	mCurrentState->Initialize();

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
	InputSystem::StaticTerminate();
	mWindow.Terminate();
}

#include "Precompiled.h"
#include "Window.h"

#include "DebugUtil.h"

// The examples have a standard main, so SDL must not replace it.
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

using namespace Omega::Core;

Window::~Window()
{
	OMEGAASSERT(mWindow == nullptr, "[Window] Terminate() must be called to clean up!");
}

bool Window::Initialize(const std::string& appName, uint32_t width, uint32_t height)
{
	OMEGAASSERT(mWindow == nullptr, "[Window] Window already initialized!");

	SDL_SetMainReady();
	if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[Window] Failed to initialize SDL: %s", SDL_GetError());
		return false;
	}

	mWindow = SDL_CreateWindow(appName.c_str(), static_cast<int>(width), static_cast<int>(height), SDL_WINDOW_RESIZABLE);
	if (mWindow == nullptr)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[Window] Failed to create the window: %s", SDL_GetError());
		SDL_QuitSubSystem(SDL_INIT_VIDEO);
		return false;
	}

	mActive = true;
	return true;
}

void Window::Terminate() noexcept
{
	if (mWindow == nullptr)
	{
		return;
	}

	SDL_DestroyWindow(mWindow);
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
	mWindow = nullptr;
	mActive = false;
}

void Window::ProcessMessage()
{
	SDL_Event event{};
	while (SDL_PollEvent(&event))
	{
		if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
		{
			mActive = false;
		}
		mEvents.Notify(event);
	}
}

#include "Precompiled.h"
#include "AppGraphics.h"

#include <SDL3/SDL.h>

using namespace Omega;
using namespace Omega::Graphics;

namespace
{
	SDL_Window* sWindow = nullptr;
	bool sHasVSync = false;
}

bool AppGraphics::Initialize(Core::Window& window)
{
	sWindow = window.GetWindow();
	if (SDL_GetWindowSurface(sWindow) == nullptr)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[App] Failed to get the window surface: %s", SDL_GetError());
		return false;
	}
	sHasVSync = SDL_SetWindowSurfaceVSync(sWindow, 1);
	SimpleDraw::InitializeBuffers();
	return true;
}

void AppGraphics::Terminate()
{
	SimpleDraw::TerminateBuffers();
	sWindow = nullptr;
}

void AppGraphics::BeginRender(Core::FpsHelper& fpsCounter)
{
	fpsCounter.BeginFrame();
}

void AppGraphics::BeginDebugUI()
{}

void AppGraphics::EndRender(Core::FpsHelper& fpsCounter)
{
	// Nothing draws the collected lines yet
	SimpleDraw::ClearBuffers();

	// The surface has to be requested again after the window is resized
	if (SDL_Surface* surface = SDL_GetWindowSurface(sWindow); surface != nullptr)
	{
		SDL_ClearSurface(surface, 0.0f, 0.0f, 0.0f, 1.0f);
		SDL_UpdateWindowSurface(sWindow);
	}
	if (!sHasVSync)
	{
		SDL_Delay(15); // about 60 frames per second
	}
	fpsCounter.EndFrame();
}

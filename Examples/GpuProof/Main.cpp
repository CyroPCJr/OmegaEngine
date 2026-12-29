#include "GpuScene.h"

#include <Graphics/Inc/DebugUI.h>
#include <Input/Inc/Input.h>

using namespace Omega;

namespace
{
	void Run(Core::Window& window, SDL_GPUDevice* device)
	{
		GpuScene scene;
		const SDL_GPUTextureFormat colorFormat = SDL_GetGPUSwapchainTextureFormat(device, window.GetWindow());
		if (!scene.Initialize(device, colorFormat))
		{
			return;
		}
		if (!Graphics::DebugUI::StaticInitialize(window, device, colorFormat))
		{
			SDL_Log("Failed to initialize DebugUI: %s", SDL_GetError());
			scene.Terminate();
			return;
		}

		Input::InputSystem input;
		input.Initialize(window);
		Core::FpsHelper fpsCounter;

		while (window.IsActive() && !input.IsKeyPressed(Input::KeyCode::ESCAPE))
		{
			window.ProcessMessage();
			input.Update();

			SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(device);
			if (commands == nullptr)
			{
				SDL_Log("Failed to acquire a command buffer: %s", SDL_GetError());
				break;
			}

			// There is no texture while the window is minimized
			SDL_GPUTexture* target = nullptr;
			uint32_t width = 0;
			uint32_t height = 0;
			bool drawn = SDL_WaitAndAcquireGPUSwapchainTexture(commands, window.GetWindow(), &target, &width, &height);
			if (drawn && target != nullptr)
			{
				const float seconds = static_cast<float>(SDL_GetTicks()) / 1000.0f;
				fpsCounter.BeginFrame();
				drawn = scene.Render(commands, target, width, height, seconds);

				Graphics::DebugUI::BeginRender();
				Graphics::DebugUI::ShowFps(Core::FpsHelper::GetCurrentFps());
				Graphics::DebugUI::EndRender(commands, target);
				fpsCounter.EndFrame();
				fpsCounter.Update();
			}
			if (!SDL_SubmitGPUCommandBuffer(commands) || !drawn)
			{
				SDL_Log("Failed to draw: %s", SDL_GetError());
				break;
			}
		}

		input.Terminate();
		Graphics::DebugUI::StaticTerminate();
		scene.Terminate();
	}
}

int main()
{
	Core::Window window;
	if (!window.Initialize("SDL GPU: triangle and cube", 1280, 720))
	{
		return 1;
	}

#if defined(_DEBUG)
	constexpr bool debugMode = true;
#else
	constexpr bool debugMode = false;
#endif

	int result = 1;
	SDL_GPUDevice* device = SDL_CreateGPUDevice(GpuScene::GetShaderFormats(), debugMode, nullptr);
	if (device != nullptr && SDL_ClaimWindowForGPUDevice(device, window.GetWindow()))
	{
		SDL_Log("Drawing with %s", SDL_GetGPUDeviceDriver(device));
		Run(window, device);
		SDL_ReleaseWindowFromGPUDevice(device, window.GetWindow());
		result = 0;
	}
	else
	{
		SDL_Log("Failed to use the GPU: %s", SDL_GetError());
	}

	SDL_DestroyGPUDevice(device);
	window.Terminate();
	return result;
}

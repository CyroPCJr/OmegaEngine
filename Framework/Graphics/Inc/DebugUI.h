#pragma once

#include <SDL3/SDL_gpu.h>

namespace Omega::Core
{
	class Window;
}

namespace Omega::Graphics::DebugUI
{
	enum class Theme
	{
		Classic,
		Dark,
		Light
	};

	// colorFormat is the format of the textures that EndRender will draw to
	bool StaticInitialize(Core::Window& window, SDL_GPUDevice* device, SDL_GPUTextureFormat colorFormat, bool docking = false, bool multiViewport = false);
	void StaticTerminate();

	void SetTheme(Theme theme);

	void BeginRender();
	// Draws over what target already has, so call it after the render passes of the scene.
	// Without commands, when the frame could not begin, it draws nothing.
	void EndRender(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* target);

	// Shows the frames per second in the top left corner. Call it between BeginRender and EndRender.
	void ShowFps(int fps);
}

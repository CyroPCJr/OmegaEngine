#pragma once

namespace Omega::Core
{
	class FpsHelper;
	class Window;
}

// What App needs from the renderer
namespace Omega::AppGraphics
{
	bool Initialize(Core::Window& window);
	void Terminate();

	void BeginRender(Core::FpsHelper& fpsCounter);
	void BeginDebugUI();
	// With showFps, the frames per second appear in the top left corner
	void EndRender(Core::FpsHelper& fpsCounter, bool showFps);
}

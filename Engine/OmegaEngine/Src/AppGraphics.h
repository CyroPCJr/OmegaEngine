#pragma once

namespace Omega::Core
{
	class FpsHelper;
	class Window;
}

// What App needs from the renderer. CMake chooses the implementation:
// AppGraphicsBlank.cpp only clears the window, and AppGraphics.cpp uses Direct3D 11,
// which is not built until the renderer is ported.
namespace Omega::AppGraphics
{
	bool Initialize(Core::Window& window);
	void Terminate();

	void BeginRender(Core::FpsHelper& fpsCounter);
	void BeginDebugUI();
	void EndRender(Core::FpsHelper& fpsCounter);
}

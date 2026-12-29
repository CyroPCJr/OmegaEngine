#include "Precompiled.h"
#include "AppGraphics.h"

using namespace Omega;
using namespace Omega::Graphics;

namespace
{
	constexpr uint32_t MAX_VERTEX_SIZE = 1024u * 1024u;
}

bool AppGraphics::Initialize(Core::Window& window)
{
	if (!GraphicsSystem::StaticInitialize(window, false))
	{
		return false;
	}

	auto& graphicsSystem = GraphicsSystem::Get()->get();
	graphicsSystem.SetClearColor(Colors::Black); // default background color
	// Outside of the main window, the debug UI has windows of its own, which it draws with the same pipeline.
	// Some Vulkan drivers have another format there, and then the debug UI stays inside the main window.
	const bool hasOwnWindows = SDL_GetGPUSwapchainTextureFormat(graphicsSystem.GetDevice(), window.GetWindow()) == GraphicsSystem::BACK_BUFFER_FORMAT;
	if (!DebugUI::StaticInitialize(window, graphicsSystem.GetDevice(), GraphicsSystem::BACK_BUFFER_FORMAT, false, hasOwnWindows))
	{
		GraphicsSystem::StaticTerminate();
		return false;
	}
	SimpleDraw::StaticInitialize(MAX_VERTEX_SIZE);
	RendererManager::StaticInitialize();
	return true;
}

void AppGraphics::Terminate()
{
	RendererManager::StaticTerminate();
	SimpleDraw::StaticTerminate();
	DebugUI::StaticTerminate();
	GraphicsSystem::StaticTerminate();
}

void AppGraphics::BeginRender(Core::FpsHelper& fpsCounter)
{
	GraphicsSystem::Get()->get().BeginRender(fpsCounter);
}

void AppGraphics::BeginDebugUI()
{
	RendererManager::Get()->get().Render();
	DebugUI::BeginRender();
}

void AppGraphics::EndRender(Core::FpsHelper& fpsCounter, bool showFps)
{
	if (showFps)
	{
		DebugUI::ShowFps(Core::FpsHelper::GetCurrentFps());
	}
	// A state that never draws them must not fill the buffers. Not earlier, because lines from Update can be drawn in DebugUI.
	SimpleDraw::ClearBuffers();
	auto& graphicsSystem = GraphicsSystem::Get()->get();
	DebugUI::EndRender(graphicsSystem.GetCommands(), graphicsSystem.GetBackBuffer());
	graphicsSystem.EndRender(fpsCounter);
}

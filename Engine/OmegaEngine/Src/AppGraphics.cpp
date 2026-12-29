#include "Precompiled.h"
#include "AppGraphics.h"

using namespace Omega;
using namespace Omega::Graphics;

namespace
{
	constexpr uint32_t MAX_VERTEX_SIZE = 1024u * 1024u;
}

// RendererManager, for the sprites and texts, is not ported yet

bool AppGraphics::Initialize(Core::Window& window)
{
	if (!GraphicsSystem::StaticInitialize(window, false))
	{
		return false;
	}

	auto& graphicsSystem = GraphicsSystem::Get()->get();
	graphicsSystem.SetClearColor(Colors::Black); // default background color
	if (!DebugUI::StaticInitialize(window, graphicsSystem.GetDevice(), GraphicsSystem::BACK_BUFFER_FORMAT, false, true))
	{
		GraphicsSystem::StaticTerminate();
		return false;
	}
	SimpleDraw::StaticInitialize(MAX_VERTEX_SIZE);
	return true;
}

void AppGraphics::Terminate()
{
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
	SimpleDraw::ClearBuffers(); // a state that never draws them must not fill the buffers
	DebugUI::BeginRender();
}

void AppGraphics::EndRender(Core::FpsHelper& fpsCounter, bool showFps)
{
	if (showFps)
	{
		DebugUI::ShowFps(Core::FpsHelper::GetCurrentFps());
	}
	auto& graphicsSystem = GraphicsSystem::Get()->get();
	DebugUI::EndRender(graphicsSystem.GetCommands(), graphicsSystem.GetBackBuffer());
	graphicsSystem.EndRender(fpsCounter);
}

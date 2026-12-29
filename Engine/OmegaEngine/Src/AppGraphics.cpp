#include "Precompiled.h"
#include "AppGraphics.h"

#pragma comment(lib, "FW1FontWrapper.lib")

using namespace Omega;
using namespace Omega::Graphics;

namespace
{
	constexpr uint32_t MAX_VERTEX_SIZE = 1024u * 1024u;
}

bool AppGraphics::Initialize(Core::Window& window)
{
	const auto& handle = window.GetWindow();
	GraphicsSystem::StaticInitialize(handle, false);
	auto& graphicsSystem = GraphicsSystem::Get()->get();
	graphicsSystem.SetClearColor(Colors::Black); // default background color
	DebugUI::StaticInitialize(handle, false, true);
	SimpleDraw::StaticInitialize(MAX_VERTEX_SIZE);
	RendererManager::StaticInitialize();
	return true;
}

void AppGraphics::Terminate()
{
	DebugUI::StaticTerminate();
	GraphicsSystem::StaticTerminate();
	SimpleDraw::StaticTerminate();
	RendererManager::StaticTerminate();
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

void AppGraphics::EndRender(Core::FpsHelper& fpsCounter)
{
	DebugUI::EndRender();
	GraphicsSystem::Get()->get().EndRender(fpsCounter);
}

#include "Precompiled.h"
#include "DebugUI.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>

using namespace Omega;
using namespace Omega::Graphics;

namespace
{
	Core::Window* sWindow = nullptr;
	Core::EventHandlerId sEventHandlerId = 0;
}

bool DebugUI::StaticInitialize(Core::Window& window, SDL_GPUDevice* device, SDL_GPUTextureFormat colorFormat, bool docking, bool multiViewport)
{
	OMEGAASSERT(sWindow == nullptr, "[DebugUI] System already initialized!");

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();

	ImGuiIO& io = ImGui::GetIO();

	if (docking)
	{
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	}

	if (multiViewport)
	{
		io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
	}

	if (!ImGui_ImplSDL3_InitForSDLGPU(window.GetWindow()))
	{
		ImGui::DestroyContext();
		return false;
	}

	ImGui_ImplSDLGPU3_InitInfo info;
	info.Device = device;
	info.ColorTargetFormat = colorFormat;
	if (!ImGui_ImplSDLGPU3_Init(&info))
	{
		ImGui_ImplSDL3_Shutdown();
		ImGui::DestroyContext();
		return false;
	}

	sWindow = &window;
	sEventHandlerId = window.GetEvents().Add([](const SDL_Event& event) { ImGui_ImplSDL3_ProcessEvent(&event); });
	return true;
}

void DebugUI::StaticTerminate()
{
	if (sWindow == nullptr)
	{
		return;
	}

	sWindow->GetEvents().Remove(sEventHandlerId);
	sWindow = nullptr;
	ImGui_ImplSDLGPU3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext();
}

void DebugUI::SetTheme(DebugUI::Theme theme)
{
	switch (theme)
	{
		case Theme::Classic:
		{
			ImGui::StyleColorsClassic();
			break;
		}
		case Theme::Dark:
		{
			ImGui::StyleColorsDark();
			break;
		}
		case Theme::Light:
		{
			ImGui::StyleColorsLight();
			break;
		}
		default:
			break;
	}
}

void DebugUI::BeginRender()
{
	ImGui_ImplSDLGPU3_NewFrame();
	ImGui_ImplSDL3_NewFrame();
	ImGui::NewFrame();
}

void DebugUI::EndRender(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* target)
{
	ImGui::Render();
	if (commands == nullptr)
	{
		return;
	}
	ImDrawData* drawData = ImGui::GetDrawData();
	ImGui_ImplSDLGPU3_PrepareDrawData(drawData, commands);

	SDL_GPUColorTargetInfo color{};
	color.texture = target;
	color.load_op = SDL_GPU_LOADOP_LOAD;
	color.store_op = SDL_GPU_STOREOP_STORE;
	if (SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(commands, &color, 1, nullptr))
	{
		ImGui_ImplSDLGPU3_RenderDrawData(drawData, commands, pass);
		SDL_EndGPURenderPass(pass);
	}

	if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
	{
		ImGui::UpdatePlatformWindows();
		ImGui::RenderPlatformWindowsDefault();
	}
}

void DebugUI::ShowFps(int fps)
{
	constexpr float margin = 10.0f;
	const ImGuiViewport* viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos({ viewport->WorkPos.x + margin, viewport->WorkPos.y + margin });
	ImGui::SetNextWindowViewport(viewport->ID);
	ImGui::SetNextWindowBgAlpha(0.5f);

	constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMove
		| ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoDocking;
	if (ImGui::Begin("FPS", nullptr, flags))
	{
		ImGui::Text("FPS: %d", fps);
	}
	ImGui::End();
}

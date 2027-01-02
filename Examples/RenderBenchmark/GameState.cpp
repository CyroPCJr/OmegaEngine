#include "GameState.h"

#include <SDL3/SDL_gpu.h>
#include <imgui.h>

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	constexpr int ROWS = 10; // and columns
	constexpr int IGNORED_FRAMES = 20; // the first ones create the pipelines
	constexpr int MEASURED_FRAMES = 200;

	struct Case
	{
		const char* name;
		bool shadows;
		bool lods;
	};
	constexpr Case CASES[] =
	{
		{ "without shadows, without lods", false, false },
		{ "without shadows, with lods", false, true },
		{ "with shadows, without lods", true, false },
		{ "with shadows, with lods", true, true }
	};

	float GetMedian(std::vector<float>& values)
	{
		const auto middle = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
		std::ranges::nth_element(values, middle);
		return *middle;
	}
}

void GameState::Initialize()
{
	GraphicsSystem::Get()->get().SetVSync(false);

	auto* cameraService = mWorld.AddService<CameraService>();
	mRenderService = mWorld.AddService<RenderService>();
	mWorld.Initialize(ROWS * ROWS + 1);

	auto& camera = cameraService->GetActiveCamera();
	camera.SetNearPlane(0.1f);
	camera.SetFarPlane(300.0f);
	camera.SetPosition({ 0.0f, 25.0f, -45.0f });
	camera.SetLookAt(Vector3::Zero);

	for (int i = 0; i < ROWS * ROWS; ++i)
	{
		mWorld.Create("Dancer", [i](GameObject& object)
		{
			constexpr float DISTANCE = 5.0f;
			auto* transform = object.AddComponent<TransformComponent>();
			transform->position = { static_cast<float>(i % ROWS - ROWS / 2) * DISTANCE, 0.0f, static_cast<float>(i / ROWS - ROWS / 2) * DISTANCE };
			transform->scale = Vector3(0.03f);
			object.AddComponent<ModelComponent>()->fileName = "../../Assets/Models/Samba/SambaDancing.model";
			object.AddComponent<AnimatorComponent>();
		});
	}
	mWorld.Create("Ground", [](GameObject& object)
	{
		object.AddComponent<TransformComponent>();
		auto* model = object.AddComponent<ModelComponent>();
		model->fileName = "../../Assets/Models/Ground/Ground.model";
		model->castShadow = false;
	});
	StartCase();
}

void GameState::Terminate()
{
	mWorld.Terminate();
}

void GameState::StartCase()
{
	RenderService::ShadowSettings shadows;
	shadows.enabled = CASES[mCase].shadows;
	shadows.distance = 80.0f;
	if (!CASES[mCase].lods)
	{
		shadows.lodPixelError = 0.0f;
	}
	mRenderService->SetShadowSettings(shadows);
	mRenderService->SetLodPixelError(CASES[mCase].lods ? RenderService::DEFAULT_LOD_PIXEL_ERROR : 0.0f);
	mFrame = 0;
	mPrepareTimes.clear();
	mFrameTimes.clear();
}

void GameState::FinishCase()
{
	LOG("RenderBenchmark -- %s: %.2f ms for each frame, %.2f ms of them to prepare it in the CPU",
		CASES[mCase].name, GetMedian(mFrameTimes), GetMedian(mPrepareTimes));
	if (++mCase == std::size(CASES))
	{
		mCase = 0;
		MainApp().Quit();
	}
	StartCase();
}

void GameState::Update([[maybe_unused]] float deltaTime)
{
	// The last frame is only ready when the GPU has nothing else to do
	if (mFrame > 0)
	{
		SDL_WaitForGPUIdle(GraphicsSystem::Get()->get().GetDevice());
		if (mFrame > IGNORED_FRAMES)
		{
			mFrameTimes.push_back(std::chrono::duration<float, std::milli>(Clock::now() - mStart).count());
			mPrepareTimes.push_back(mPrepareTime);
		}
	}
	if (mFrame == IGNORED_FRAMES + MEASURED_FRAMES)
	{
		FinishCase();
	}
	++mFrame;
	mWorld.Update(1.0f / 60.0f); // the same poses on every computer
}

void GameState::Render()
{
	mStart = Clock::now();
	mWorld.Render();
	mPrepareTime = std::chrono::duration<float, std::milli>(Clock::now() - mStart).count();
}

void GameState::DebugUI()
{
	ImGui::Begin("Render benchmark", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	ImGui::Text("%zu of %zu: %s", mCase + 1, std::size(CASES), CASES[mCase].name);
	ImGui::End();
}

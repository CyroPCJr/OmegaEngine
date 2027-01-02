#include "GameState.h"

#include <SDL3/SDL_gpu.h>
#include <imgui.h>

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	constexpr int ROWS = 10; // and columns
	constexpr int IGNORED_FRAMES = 20; // the first ones create the pipelines and choose the repetitions
	constexpr int MEASURED_FRAMES = 60;

	// Some systems only give a new image to the window when the screen shows the last one, even without VSync. So each
	// frame draws the scene many times, until it takes much longer than that.
	constexpr float MIN_FRAME_TIME = 50.0f; // in milliseconds
	constexpr int MAX_REPETITIONS = 256;

	struct Case
	{
		const char* name;
		bool shadows; // of the directional light
		bool localLights = false;
		bool spotShadow = false;
		bool pointShadow = false;
	};
	constexpr Case CASES[] =
	{
		{ "without shadows", false },
		{ "with shadows", true },
		{ "with a spot and a point light, without shadows", false, true },
		{ "with a spot and a point light, and the shadows of the spot light", false, true, true },
		{ "with a spot and a point light, and the shadows of the point light", false, true, false, true }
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
	const auto& graphicsSystem = GraphicsSystem::Get()->get();
	mHasTarget = mTarget.Initialize(graphicsSystem.GetBackBufferWidth(), graphicsSystem.GetBackBufferHeight(), RenderTarget::Format::RGBA_U8);
	StartCase();
}

void GameState::Terminate()
{
	mTarget.Terminate();
	mWorld.Terminate();
}

void GameState::StartCase()
{
	RenderService::ShadowSettings shadows;
	const Case& current = CASES[mCase];
	shadows.enabled = current.shadows || current.spotShadow || current.pointShadow;
	shadows.distance = current.shadows ? 80.0f : 0.0f; // zero turns off only the ones of the directional light
	mRenderService->SetShadowSettings(shadows);

	auto& lights = mRenderService->GetLocalLights();
	lights.Clear();
	if (current.localLights)
	{
		SpotLight spot; // from above, on most of the crowd
		spot.position = { 0.0f, 30.0f, 0.0f };
		spot.range = 60.0f;
		spot.diffuse = Colors::Orange;
		spot.castShadow = current.spotShadow;
		lights.Add(spot);

		PointLight point; // between the dancers
		point.position = { 2.5f, 4.0f, 2.5f };
		point.range = 15.0f;
		point.diffuse = Colors::DeepSkyBlue;
		point.castShadow = current.pointShadow;
		lights.Add(point);
	}
	mFrame = 0;
	mRepetitions = 1;
	mPrepareTimes.clear();
	mFrameTimes.clear();
}

void GameState::FinishCase()
{
	LOG("RenderBenchmark -- %s: %.3f ms to draw the scene, %.3f ms of them to prepare it in the CPU (%d times in each frame)",
		CASES[mCase].name, GetMedian(mFrameTimes), GetMedian(mPrepareTimes), mRepetitions);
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
		const float frameTime = std::chrono::duration<float, std::milli>(Clock::now() - mStart).count();
		if (mFrame > IGNORED_FRAMES)
		{
			mFrameTimes.push_back(frameTime / static_cast<float>(mRepetitions));
			mPrepareTimes.push_back(mPrepareTime / static_cast<float>(mRepetitions));
		}
		else if (mHasTarget && frameTime < MIN_FRAME_TIME && mRepetitions < MAX_REPETITIONS)
		{
			mRepetitions *= 2;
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
	for (int i = 1; i < mRepetitions; ++i)
	{
		mTarget.BeginRender();
		mWorld.Render();
		mTarget.EndRender();
	}
	mWorld.Render(); // the one that the window shows
	mPrepareTime = std::chrono::duration<float, std::milli>(Clock::now() - mStart).count();
}

void GameState::DebugUI()
{
	ImGui::Begin("Render benchmark", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	ImGui::Text("%zu of %zu: %s", mCase + 1, std::size(CASES), CASES[mCase].name);
	ImGui::End();
}

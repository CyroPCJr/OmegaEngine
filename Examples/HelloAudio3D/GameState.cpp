#include "GameState.h"

#include <imgui.h>

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Input;
using namespace Omega::Math;

namespace
{
	constexpr float CAR_RADIUS = 15.0f; // of its path around the center
	constexpr float COIN_INTERVAL = 1.0f; // in seconds

	GameObjectHandle CreateSource(GameWorld& world, std::string_view name, const char* fileName, const Vector3& position, bool loop)
	{
		return world.Create(name, [&](GameObject& object)
		{
			object.AddComponent<TransformComponent>()->position = position;
			auto* source = object.AddComponent<AudioSourceComponent>();
			source->fileName = fileName;
			source->loop = loop;
			source->playOnStart = loop;
			source->minDistance = 3.0f;
			source->maxDistance = 40.0f;
		});
	}

	Vector3 GetPosition(GameObjectHandle object)
	{
		return object->GetComponent<TransformComponent>()->GetWorldPosition();
	}
}

void GameState::Initialize()
{
	GraphicsSystem::Get()->get().SetClearColor(Colors::Black);

	mCameraService = mWorld.AddService<CameraService>();
	mWorld.AddService<AudioService>();
	mWorld.Initialize(10);

	auto& camera = mCameraService->GetActiveCamera();
	camera.SetNearPlane(0.1f);
	camera.SetPosition({ 0.0f, 3.0f, -8.0f });
	camera.SetLookAt({ 0.0f, 1.0f, 0.0f });

	mCar = CreateSource(mWorld, "Car", "../../Assets/Sounds/Engine.wav", { CAR_RADIUS, 1.0f, 0.0f }, true);
	mCoin = CreateSource(mWorld, "Coin", "../../Assets/Sounds/Coin.wav", { -6.0f, 1.0f, 4.0f }, false);
}

void GameState::Terminate()
{
	mWorld.Terminate();
	Audio::AudioSystem::Get()->get().UnloadSounds();
}

void GameState::Update(float deltaTime)
{
	MoveCamera(deltaTime);

	mCarAngle = std::fmod(mCarAngle + (mCarSpeed / CAR_RADIUS * deltaTime), Constants::TwoPi);
	mCar->GetComponent<TransformComponent>()->position = { std::cos(mCarAngle) * CAR_RADIUS, 1.0f, std::sin(mCarAngle) * CAR_RADIUS };

	mCoinTime -= deltaTime;
	if (mCoinTime <= 0.0f)
	{
		mCoinTime = COIN_INTERVAL;
		mCoin->GetComponent<AudioSourceComponent>()->Play();
	}

	mWorld.Update(deltaTime);
}

void GameState::MoveCamera(float deltaTime)
{
	const auto& input = InputSystem::Get()->get();
	const float moveDelta = (input.IsKeyDown(KeyCode::LSHIFT) ? 30.0f : 10.0f) * deltaTime;
	auto& camera = mCameraService->GetActiveCamera();
	if (input.IsKeyDown(KeyCode::W)) camera.Walk(moveDelta);
	if (input.IsKeyDown(KeyCode::S)) camera.Walk(-moveDelta);
	if (input.IsKeyDown(KeyCode::D)) camera.Strafe(moveDelta);
	if (input.IsKeyDown(KeyCode::A)) camera.Strafe(-moveDelta);
	if (input.IsMouseDown(MouseButton::RBUTTON))
	{
		camera.Yaw(static_cast<float>(input.GetMouseMoveX()) * deltaTime);
		camera.Pitch(static_cast<float>(input.GetMouseMoveY()) * deltaTime);
	}
}

void GameState::Render()
{
	mWorld.Render();

	const bool coinPlays = mCoin->GetComponent<AudioSourceComponent>()->IsPlaying();
	SimpleDraw::AddSphere(GetPosition(mCar), 1.0f, 8, 12, Colors::OrangeRed);
	SimpleDraw::AddSphere(GetPosition(mCoin), coinPlays ? 0.7f : 0.5f, 8, 12, coinPlays ? Colors::Yellow : Colors::Goldenrod);
	SimpleDraw::AddGroundPlane(60.0f);
	SimpleDraw::Render(mCameraService->GetActiveCamera());
}

void GameState::DebugUI()
{
	const ImVec2 corner = ImGui::GetMainViewport()->Pos;
	ImGui::SetNextWindowPos({ corner.x + 40.0f, corner.y + 40.0f }, ImGuiCond_FirstUseEver);
	ImGui::Begin("Hello Audio 3D", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	if (!Audio::AudioSystem::Get()->get().HasDevice())
	{
		ImGui::TextUnformatted("No sound device: everything plays in silence.");
	}
	ImGui::TextUnformatted("Use headphones. Move with W, A, S and D, and turn with the right mouse button.");

	const Vector3& listener = mCameraService->GetActiveCamera().GetPosition();
	ImGui::Text("Car (red): %.1f units away", Distance(GetPosition(mCar), listener));
	ImGui::Text("Coin (yellow): %.1f units away", Distance(GetPosition(mCoin), listener));
	ImGui::SliderFloat("Car speed", &mCarSpeed, 0.0f, 60.0f);

	auto* engine = mCar->GetComponent<AudioSourceComponent>();
	bool engineOn = engine->IsPlaying();
	if (ImGui::Checkbox("Engine", &engineOn))
	{
		if (engineOn) engine->Play();
		else engine->Stop(0.2f);
	}
	// It starts the sound again, because the sound reads this setting when it starts
	if (ImGui::SliderFloat("Doppler", &engine->doppler, 0.0f, 3.0f) && engine->IsPlaying()) engine->Play();
	ImGui::End();
}

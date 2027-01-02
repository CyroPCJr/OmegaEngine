#include "GameState.h"

#include "DancerComponent.h"
#include "GuardComponent.h"
#include "PlayerComponent.h"

using namespace NightDance;
using namespace Omega;
using namespace Omega::Audio;
using namespace Omega::Graphics;
using namespace Omega::Input;
using namespace Omega::Math;

namespace
{
	constexpr int LIVES = 3;
	constexpr float MAX_DELTA_TIME = 0.1f; // the first frame includes the time to load the scene
	constexpr float WAKE_DISTANCE = 2.6f;
	constexpr float ALERT_MUSIC_TIME = 3.0f; // after the last guard gives up
	constexpr float HELP_TIME = 8.0f;

	constexpr Vector3 CAMERA_OFFSET{ 0.0f, 21.0f, -13.0f };
	constexpr Vector3 WON_CAMERA_OFFSET{ 0.0f, 43.0f, -18.0f };
	constexpr float CAMERA_RATE = 5.0f;
	constexpr float CAMERA_MARGIN = 11.0f; // from the sides of the warehouse

	constexpr float CRATE_EXTEND = 1.1f; // half of the size
	constexpr float GUARD_SCALE = 1.15f;

	const std::filesystem::path MODELS = "../../Assets/Models";
	const std::filesystem::path DANCER_MODEL = MODELS / "Samba/SambaDancing.model";
	constexpr float DANCER_SCALE = 0.021f; // the model is in centimeters

	constexpr Color DANCER_COLORS[] = { Colors::HotPink, Colors::DeepSkyBlue, Colors::Lime, Colors::Orange, Colors::MediumPurple };

	Vector3 ToWorld(const Vector2& position, float height)
	{
		return { position.x, height, position.y };
	}

	ModelComponent* AddModel(GameObject& object, const std::filesystem::path& fileName)
	{
		auto* model = object.AddComponent<ModelComponent>();
		model->fileName = fileName.string();
		model->material.specular = Colors::Black;
		return model;
	}

	void DrawCenteredText(std::wstring_view text, float y, float size, const Color& color)
	{
		// The characters of the font all have the same width
		constexpr float WIDTH = 0.6f;
		const auto screenWidth = static_cast<float>(GraphicsSystem::Get()->get().GetBackBufferWidth());
		const float x = (screenWidth - (static_cast<float>(text.size()) * size * WIDTH)) * 0.5f;
		RendererManager::Get()->get().DrawScreenText(text, { x, y }, size, color);
	}
}

void GameState::Initialize()
{
	BindActions();

	mCameraService = mWorld.AddService<CameraService>();
	auto* physicsService = mWorld.AddService<PhysicsService>();
	mWorld.AddService<AudioService>();
	auto* renderService = mWorld.AddService<RenderService>();
	mWorld.Initialize(200);

	auto& camera = mCameraService->GetActiveCamera();
	camera.SetNearPlane(0.5f);
	camera.SetFarPlane(150.0f);

	// More steps than the default, because a screen can show more than 60 frames per second
	physicsService->GetPhysicsWorld().Initilize({ .gravity = { 0.0f, -20.0f, 0.0f }, .timeStep = 1.0f / 120.0f });

	// Almost dark, without shadows of its own. The other lights make the shadows.
	renderService->SetDirectionalLight({ Normalize(Vector3(0.3f, -1.0f, 0.4f)), 0.0f, { 0.08f, 0.08f, 0.14f, 1.0f }, { 0.14f, 0.15f, 0.26f, 1.0f }, Colors::Black });
	auto shadows = renderService->GetShadowSettings();
	shadows.distance = 0.0f;
	shadows.localMapSize = 1024;
	renderService->SetShadowSettings(shadows);
	// The samba is only for the pose of who sleeps, because it takes the dancer some meters away from the object
	renderService->AddAnimations(DANCER_MODEL, MODELS / "Capoeira/Capoeira.model");

	CreateWarehouse();
	StartRound();
	mCameraTarget = ToWorld(mLevel.GetPlayer(), 0.0f);
	mCameraOffset = CAMERA_OFFSET;
	AudioSystem::Get()->get().PlayMusic("../../Assets/Sounds/Calm.ogg", { .volume = 0.5f });
}

void GameState::Terminate()
{
	EndRound();
	mWorld.Terminate();
	AudioSystem::Get()->get().StopMusic();
	AudioSystem::Get()->get().UnloadSounds();
}

void GameState::BindActions()
{
	mActions.Bind("MoveX", KeyCode::D);
	mActions.Bind("MoveX", KeyCode::A, -1.0f);
	mActions.Bind("MoveX", KeyCode::RIGHT);
	mActions.Bind("MoveX", KeyCode::LEFT, -1.0f);
	mActions.Bind("MoveX", GamePadAxis::LeftX);
	mActions.Bind("MoveZ", KeyCode::W);
	mActions.Bind("MoveZ", KeyCode::S, -1.0f);
	mActions.Bind("MoveZ", KeyCode::UP);
	mActions.Bind("MoveZ", KeyCode::DOWN, -1.0f);
	mActions.Bind("MoveZ", GamePadAxis::LeftY);
	mActions.Bind("Jump", KeyCode::SPACE);
	mActions.Bind("Jump", GamePadButton::A);
	mActions.Bind("Restart", KeyCode::ENTER);
	mActions.Bind("Restart", GamePadButton::Start);
}

void GameState::CreateWarehouse()
{
	const Vector2 size = mLevel.GetSize();
	mAIWorld.Initialize({ size, Level::CELL_SIZE });

	auto& physicsWorld = mWorld.GetService<PhysicsService>()->GetPhysicsWorld();
	physicsWorld.AddStaticPlane({ Vector3::YAxis, 0.0f });

	mWorld.Create("Floor", [&size](GameObject& object)
	{
		object.AddComponent<TransformComponent>()->position = ToWorld(size * 0.5f, 0.0f);
		AddModel(object, MODELS / "DanceFloor/DanceFloor.model")->castShadow = false;
	});

	for (const Level::Wall& wall : mLevel.GetWalls())
	{
		mWorld.Create("Wall", [&wall](GameObject& object)
		{
			constexpr float HALF_HEIGHT = Level::WALL_HEIGHT * 0.5f;
			auto* transform = object.AddComponent<TransformComponent>();
			transform->position = ToWorld(wall.center, HALF_HEIGHT);
			transform->scale = { wall.extend.x, HALF_HEIGHT, wall.extend.y };
			AddModel(object, MODELS / "Block/Block.model")->material.diffuse = { 0.55f, 0.5f, 0.75f, 1.0f };
		});

		// Higher than it looks, so that the ball cannot jump over it from a crate
		constexpr float BODY_HALF_HEIGHT = 10.0f;
		physicsWorld.AddStaticOBB({ Quaternion::Identity, ToWorld(wall.center, BODY_HALF_HEIGHT), { wall.extend.x, BODY_HALF_HEIGHT, wall.extend.y } });

		const Vector2 min = wall.center - wall.extend;
		const Vector2 max = wall.center + wall.extend;
		mAIWorld.AddWalls({ min.x, min.y, max.x, min.y });
		mAIWorld.AddWalls({ min.x, max.y, max.x, max.y });
		mAIWorld.AddWalls({ min.x, min.y, min.x, max.y });
		mAIWorld.AddWalls({ max.x, min.y, max.x, max.y });
	}
}

void GameState::StartRound()
{
	EndRound();

	for (const Vector2& position : mLevel.GetCrates())
	{
		mCrates.push_back(CreateCrate(position));
	}
	CreatePlayer();
	for (size_t i = 0; i < mLevel.GetDancers().size(); ++i)
	{
		CreateDancer(mLevel.GetDancers()[i], i);
	}
	for (const Vector2& position : mLevel.GetGuards())
	{
		CreateGuard(position);
	}

	mPhase = Phase::Playing;
	mAwakeCount = 0;
	mLives = LIVES;
	mTime = 0.0f;
}

void GameState::EndRound()
{
	// The lights of the dancers and of the guards are their children, so they go away together
	for (auto* objects : { &mGuards, &mDancers, &mCrates })
	{
		for (const GameObjectHandle& object : *objects)
		{
			mWorld.Destroy(object);
		}
		objects->clear();
	}
	mWorld.Destroy(mPlayer);
	mWorld.Destroy(mPlayerLight);
}

GameObjectHandle GameState::CreateCrate(const Vector2& position)
{
	return mWorld.Create("Crate", [&position](GameObject& object)
	{
		auto* transform = object.AddComponent<TransformComponent>();
		transform->position = ToWorld(position, CRATE_EXTEND);
		transform->scale = Vector3(CRATE_EXTEND);
		object.AddComponent<ColliderComponent>(); // one unit to each side, times the scale
		auto* body = object.AddComponent<RigidBodyComponent>();
		body->mass = 0.5f;
		body->friction = 0.4f;
		body->bounce = 0.0f;
		AddModel(object, MODELS / "Crate/Crate.model");
	});
}

void GameState::CreatePlayer()
{
	mPlayer = mWorld.Create("Player", [this](GameObject& object)
	{
		auto* transform = object.AddComponent<TransformComponent>();
		transform->position = ToWorld(mLevel.GetPlayer(), PlayerComponent::RADIUS);
		transform->scale = Vector3(PlayerComponent::RADIUS);
		object.AddComponent<ColliderComponent>();
		auto* body = object.AddComponent<RigidBodyComponent>();
		body->sphere = true;
		body->friction = 0.9f;
		auto* model = AddModel(object, MODELS / "DiscoBall/DiscoBall.model");
		model->material.ambient = Color(6.0f, 6.0f, 6.0f, 1.0f); // it shines
		model->castShadow = false; // its light is right above it
		auto* player = object.AddComponent<PlayerComponent>();
		player->actions = &mActions;
		player->crates = &mCrates;
	});

	// It is not a child of the ball, because it would turn with it
	mPlayerLight = mWorld.Create("PlayerLight", [](GameObject& object)
	{
		object.AddComponent<TransformComponent>();
		auto* light = object.AddComponent<PointLightComponent>();
		light->range = 15.0f;
		light->diffuse = { 1.3f, 1.3f, 1.5f, 1.0f };
		light->castShadow = true;
	});
}

void GameState::CreateDancer(const Vector2& position, size_t index)
{
	const Color& color = DANCER_COLORS[index % std::size(DANCER_COLORS)];
	const GameObjectHandle light = mWorld.Create("DancerLight", [&color](GameObject& object)
	{
		object.AddComponent<TransformComponent>()->position = Vector3(0.0f, 4.5f, 1.0f) / DANCER_SCALE; // in front of the dancer
		auto* component = object.AddComponent<PointLightComponent>();
		component->range = 13.0f;
		component->diffuse = color;
		component->enabled = false;
	});
	const GameObjectHandle dancer = mWorld.Create("Dancer", [&](GameObject& object)
	{
		auto* transform = object.AddComponent<TransformComponent>();
		transform->position = ToWorld(position, 0.0f);
		transform->rotation = Quaternion::RotationAxis(Vector3::YAxis, Constants::Pi); // to the camera
		transform->scale = Vector3(DANCER_SCALE);

		auto* collider = object.AddComponent<ColliderComponent>();
		collider->center = Vector3(0.0f, 0.8f, 0.0f) / DANCER_SCALE;
		collider->extend = Vector3(0.8f / DANCER_SCALE);
		auto* body = object.AddComponent<RigidBodyComponent>();
		body->mass = 0.0f;
		body->sphere = true;

		auto* sound = object.AddComponent<AudioSourceComponent>();
		sound->fileName = "../../Assets/Sounds/Coin.wav";
		sound->playOnStart = false;
		sound->minDistance = 20.0f; // the camera hears, and it is far from the floor
		sound->maxDistance = 60.0f;

		AddModel(object, DANCER_MODEL)->material.ambient = Color(7.0f, 7.0f, 7.0f, 1.0f); // to see it in the dark
		object.AddComponent<AnimatorComponent>();
		auto* component = object.AddComponent<DancerComponent>();
		component->light = light;
		component->color = color;
		component->danceSpeed = 0.85f + (0.1f * static_cast<float>(index)); // not all of them the same
	});
	light->SetParent(dancer);
	mDancers.push_back(dancer);
}

void GameState::CreateGuard(const Vector2& position)
{
	const GameObjectHandle light = mWorld.Create("GuardLight", [](GameObject& object)
	{
		constexpr float PITCH = 7.0f * Constants::DegToRad; // to the floor
		auto* transform = object.AddComponent<TransformComponent>();
		transform->position = { 0.0f, 0.9f, 1.0f };
		transform->rotation = Quaternion::RotationAxis(Vector3::XAxis, PITCH);
		object.AddComponent<SpotLightComponent>()->castShadow = true;
	});
	const GameObjectHandle guard = mWorld.Create("Guard", [&](GameObject& object)
	{
		auto* transform = object.AddComponent<TransformComponent>();
		transform->position = ToWorld(position, GUARD_SCALE * 0.71f); // the center of the model is in its middle
		transform->scale = Vector3(GUARD_SCALE);
		object.AddComponent<ColliderComponent>()->extend = { 0.65f, 0.7f, 1.5f };
		object.AddComponent<RigidBodyComponent>()->mass = 0.0f;

		auto* engine = object.AddComponent<AudioSourceComponent>();
		engine->fileName = "../../Assets/Sounds/Engine.wav";
		engine->loop = true;
		engine->volume = 0.7f;
		engine->minDistance = 18.0f;
		engine->maxDistance = 45.0f;

		auto* model = AddModel(object, MODELS / "Tank/tank.model");
		model->material.ambient = Color(7.0f, 7.0f, 7.0f, 1.0f); // to see it in the dark
		model->material.diffuse = Color(2.0f, 2.0f, 2.0f, 1.0f);
		model->castShadow = false; // its light is inside of its shape
		auto* component = object.AddComponent<GuardComponent>();
		component->level = &mLevel;
		component->aiWorld = &mAIWorld;
		component->player = mPlayer->GetComponent<PlayerComponent>();
		component->crates = &mCrates;
		component->guards = &mGuards;
		component->light = light;
	});
	light->SetParent(guard);
	mGuards.push_back(guard);
}

void GameState::Update(float deltaTime)
{
	deltaTime = std::min(deltaTime, MAX_DELTA_TIME);

	if (mPhase != Phase::Playing && mActions.IsPressed(InputSystem::Get()->get(), "Restart"))
	{
		StartRound();
	}

	mAIWorld.Update();
	mWorld.Update(deltaTime);

	if (mPhase == Phase::Playing)
	{
		mTime += deltaTime;
		WakeUpDancers();
		CatchPlayer();
	}
	UpdateMusic(deltaTime);
	UpdateCamera(deltaTime);
}

void GameState::WakeUpDancers()
{
	const Vector3& player = mPlayer->GetComponent<PlayerComponent>()->GetPosition();
	for (const GameObjectHandle& object : mDancers)
	{
		auto* dancer = object->GetComponent<DancerComponent>();
		const Vector3& position = object->GetComponent<TransformComponent>()->position;
		if (dancer->IsAwake() || Distance(position, player) > WAKE_DISTANCE) continue;

		dancer->WakeUp();
		++mAwakeCount;

		// The closest guard hears it
		const Vector2 place{ position.x, position.z };
		const auto closest = std::ranges::min_element(mGuards, {}, [&place](const GameObjectHandle& guard)
		{
			return Distance(guard->GetComponent<GuardComponent>()->GetPosition(), place);
		});
		if (closest != mGuards.end())
		{
			(*closest)->GetComponent<GuardComponent>()->Hear({ player.x, player.z });
		}
	}
	if (mAwakeCount == mDancers.size())
	{
		Win();
	}
}

void GameState::CatchPlayer()
{
	auto* player = mPlayer->GetComponent<PlayerComponent>();
	if (mPhase != Phase::Playing || player->IsSafe()) return;

	const bool caught = std::ranges::any_of(mGuards, [player](const GameObjectHandle& guard) { return guard->GetComponent<GuardComponent>()->Touches(*player); });
	if (!caught) return;

	--mLives;
	if (mLives > 0)
	{
		player->Respawn();
		return;
	}
	mPhase = Phase::Lost;
	player->canMove = false;
	for (const GameObjectHandle& guard : mGuards)
	{
		guard->GetComponent<GuardComponent>()->TurnOff();
	}
}

void GameState::Win()
{
	mPhase = Phase::Won;
	for (const GameObjectHandle& guard : mGuards)
	{
		guard->GetComponent<GuardComponent>()->TurnOff();
	}
}

void GameState::UpdateMusic(float deltaTime)
{
	const bool isChase = std::ranges::any_of(mGuards, [](const GameObjectHandle& guard) { return guard->GetComponent<GuardComponent>()->GetMode() == GuardComponent::Mode::Chase; });
	// The party also has the fast music
	mAlertTime = isChase || mPhase == Phase::Won ? ALERT_MUSIC_TIME : mAlertTime - deltaTime;
	if (const bool alert = mAlertTime > 0.0f; alert != mAlertMusic)
	{
		mAlertMusic = alert;
		AudioSystem::Get()->get().PlayMusic(alert ? "../../Assets/Sounds/Battle.ogg" : "../../Assets/Sounds/Calm.ogg", { .volume = 0.5f, .fadeTime = 0.8f });
	}
}

void GameState::UpdateCamera(float deltaTime)
{
	const Vector3& player = mPlayer->GetComponent<PlayerComponent>()->GetPosition();
	mPlayerLight->GetComponent<TransformComponent>()->position = player + Vector3(0.0f, 1.6f, 0.0f);

	const bool won = mPhase == Phase::Won;
	// It does not go to the corners, to not show what is outside
	const Vector2 size = mLevel.GetSize();
	const Vector3 place{ Clamp(player.x, CAMERA_MARGIN, size.x - CAMERA_MARGIN), 0.0f, Clamp(player.z, CAMERA_MARGIN, size.y - CAMERA_MARGIN) };
	const Vector3 target = won ? ToWorld(size * 0.5f, 0.0f) - Vector3(0.0f, 0.0f, 2.0f) : place;
	const float rate = won ? 1.0f : CAMERA_RATE;
	const float step = 1.0f - std::exp(-rate * deltaTime); // the same speed with any frame rate
	mCameraTarget += (target - mCameraTarget) * step;
	mCameraOffset += ((won ? WON_CAMERA_OFFSET : CAMERA_OFFSET) - mCameraOffset) * step;

	auto& camera = mCameraService->GetActiveCamera();
	camera.SetPosition(mCameraTarget + mCameraOffset);
	camera.SetLookAt(mCameraTarget);
}

void GameState::Render()
{
	mWorld.Render();

	const auto& graphicsSystem = GraphicsSystem::Get()->get();
	const auto height = static_cast<float>(graphicsSystem.GetBackBufferHeight());
	const float textSize = height / 24.0f;
	const float margin = textSize * 0.7f;
	auto& renderer = RendererManager::Get()->get();
	renderer.DrawScreenText(L"Dancers " + std::to_wstring(mAwakeCount) + L"/" + std::to_wstring(mDancers.size()), { margin, margin }, textSize, Colors::HotPink);
	renderer.DrawScreenText(L"Lives " + std::to_wstring(mLives), { margin, margin + textSize * 1.2f }, textSize, Colors::White);
	renderer.DrawScreenText(L"Time " + std::to_wstring(static_cast<int>(mTime)), { margin, margin + textSize * 2.4f }, textSize, Colors::LightGray);

	switch (mPhase)
	{
	case Phase::Playing:
		if (mTime < HELP_TIME)
		{
			DrawCenteredText(L"Wake up the dancers and hide from the guards", height * 0.78f, textSize, Colors::White);
			DrawCenteredText(L"Move: WASD or arrows   Jump: Space", height * 0.84f, textSize, Colors::LightGray);
		}
		break;
	case Phase::Won:
		DrawCenteredText(L"Everybody dances!", height * 0.12f, textSize * 2.0f, Colors::Gold);
		DrawCenteredText(L"Press Enter to play again", height * 0.88f, textSize, Colors::White);
		break;
	case Phase::Lost:
		DrawCenteredText(L"The party is over", height * 0.4f, textSize * 2.0f, Colors::Tomato);
		DrawCenteredText(L"Press Enter to try again", height * 0.52f, textSize, Colors::White);
		break;
	}
}

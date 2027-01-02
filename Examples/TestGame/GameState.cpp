#include "GameState.h"

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Input;
using namespace Omega::Math;
using namespace Omega::Physics;

namespace
{
	void CreateBody(GameWorld& world, std::string_view name, const Vector3& position, const Vector3& extend, float mass, bool sphere)
	{
		world.Create(name, [&](GameObject& object)
		{
			object.AddComponent<TransformComponent>()->position = position;
			object.AddComponent<ColliderComponent>()->extend = extend;
			auto* body = object.AddComponent<RigidBodyComponent>();
			body->mass = mass;
			body->sphere = sphere;
		});
	}
}

void GameState::Initialize()
{
	GraphicsSystem::Get()->get().SetClearColor(Colors::Black);

	mCameraService = mWorld.AddService<CameraService>();
	auto* physicsService = mWorld.AddService<PhysicsService>();
	mWorld.AddService<RenderService>();
	mWorld.Initialize(100);
	physicsService->GetPhysicsWorld().AddStaticPlane({ Vector3::YAxis, 0.0f });

	auto& camera = mCameraService->GetActiveCamera();
	camera.SetNearPlane(0.1f);
	camera.SetFarPlane(300.0f);
	camera.SetPosition({ 0.0f, 10.0f, -30.0f });
	camera.SetLookAt({ 0.0f, 0.0f, 0.0f });

	/*mWorld.Create("../../Assets/Templates/tallBox.json", "Cyro");
	mWorld.Create("../../Assets/Templates/longBox.json", "Cyro");
	mWorld.Create("../../Assets/Templates/fatBox.json", "Cyro");*/
	mWorld.Create({ "../../Assets/Templates/tallBox.json",
		"../../Assets/Templates/longBox.json",
		"../../Assets/Templates/fatBox.json" }, "Cyro");
		//mWorld.Create("../../Assets/Templates/test.json", "Test");
	mWorld.Create("../../Assets/Templates/dancer.json", "Dancer");

	// It receives the shadow of the dancer
	mWorld.Create("Ground", [](GameObject& object)
	{
		object.AddComponent<TransformComponent>();
		auto* model = object.AddComponent<ModelComponent>();
		model->fileName = "../../Assets/Models/Ground/Ground.model";
		model->castShadow = false;
		model->material.specular = Colors::Black;
	});

	// A warm spot on the dancer, from above and in front
	mWorld.Create("Spot", [](GameObject& object)
	{
		auto* transform = object.AddComponent<TransformComponent>();
		transform->position = { 0.0f, 18.0f, -6.0f };
		transform->rotation = Quaternion::RotationAxis(Vector3::XAxis, 45.0f * Constants::DegToRad);
		auto* light = object.AddComponent<SpotLightComponent>();
		light->range = 40.0f;
		light->diffuse = Colors::Orange;
		light->castShadow = true;
	});

	for (int i = 0; i < 5; ++i)
	{
		const float height = 6.0f + (static_cast<float>(i) * 2.5f);
		CreateBody(mWorld, "Box", { 10.0f, height, -2.0f }, Vector3::One, 1.0f, false);
		CreateBody(mWorld, "Ball", { -10.0f + (static_cast<float>(i) * 0.1f), height, -2.0f }, Vector3::One, 1.0f, true);
	}

	// The bar is a child of the pivot, which turns in Update, and it pushes the boxes
	mPivot = mWorld.Create("Pivot", [](GameObject& object) { object.AddComponent<TransformComponent>()->position = { 10.0f, 1.0f, -9.0f }; });
	CreateBody(mWorld, "Bar", { 5.0f, 0.0f, 0.0f }, { 3.0f, 0.5f, 0.5f }, 0.0f, false);
	mWorld.Find("Bar")->SetParent(mPivot);

	// A lamp at the end of the bar, which turns with it
	const GameObjectHandle lamp = mWorld.Create("Lamp", [](GameObject& object)
	{
		object.AddComponent<TransformComponent>()->position = { 9.0f, 2.0f, 0.0f };
		auto* light = object.AddComponent<PointLightComponent>();
		light->range = 12.0f;
		light->diffuse = Colors::DeepSkyBlue;
		light->castShadow = true;
	});
	lamp->SetParent(mPivot);
}

void GameState::Terminate()
{
	mWorld.Terminate();
}

void GameState::Update(float deltaTime)
{
	const auto& inputSystem = InputSystem::Get()->get();

	const float kMoveSpeed = inputSystem.IsKeyDown(KeyCode::LSHIFT) ? 100.0f : 10.0f;
	constexpr float kTurnSpeed = 1.0f;
	const float moveDelta = kMoveSpeed * deltaTime;
	const float turnDelta = kTurnSpeed * deltaTime;

	auto& camera = mCameraService->GetActiveCamera();

	if (inputSystem.IsKeyDown(KeyCode::W))
	{
		camera.Walk(moveDelta);
	}

	if (inputSystem.IsKeyDown(KeyCode::S))
	{
		camera.Walk(-moveDelta);
	}
	if (inputSystem.IsKeyDown(KeyCode::D))
	{
		camera.Strafe(moveDelta);
	}
	if (inputSystem.IsKeyDown(KeyCode::A))
	{
		camera.Strafe(-moveDelta);
	}
	if (inputSystem.IsMouseDown(MouseButton::RBUTTON))
	{
		const float mouseXDelta = static_cast<float>(inputSystem.GetMouseMoveX()) * turnDelta;
		const float mouseYDelta = static_cast<float>(inputSystem.GetMouseMoveY()) * turnDelta;
		camera.Yaw(mouseXDelta);
		camera.Pitch(mouseYDelta);
	}

	auto& pivotRotation = mPivot->GetComponent<TransformComponent>()->rotation;
	pivotRotation = Normalize(Quaternion::RotationAxis(Vector3::YAxis, 0.5f * deltaTime) * pivotRotation);

	mWorld.Update(deltaTime);
}

void GameState::Render()
{
	mWorld.Render();

	SimpleDraw::Render(mCameraService->GetActiveCamera());
}

void GameState::DebugUI()
{
	mWorld.DebugUI();
	mWorld.GetService<PhysicsService>()->GetPhysicsWorld().DebugDraw();
}

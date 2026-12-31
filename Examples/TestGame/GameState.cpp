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
	auto* renderService = mWorld.AddService<RenderService>();
	mWorld.Initialize(100);
	physicsService->GetPhysicsWorld().AddStaticPlane({ Vector3::YAxis, 0.0f });

	// A warm spot on the dancer, from above and in front
	SpotLight spotLight;
	spotLight.position = { 0.0f, 18.0f, -6.0f };
	spotLight.range = 40.0f;
	spotLight.direction = { 0.0f, -1.0f, 1.0f };
	spotLight.diffuse = Colors::Orange;
	renderService->GetLocalLights().Add(spotLight);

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

	SimpleDraw::AddGroundPlane(30.0f);
	SimpleDraw::Render(mCameraService->GetActiveCamera());
}

void GameState::DebugUI()
{
	mWorld.DebugUI();
	mWorld.GetService<PhysicsService>()->GetPhysicsWorld().DebugDraw();
}

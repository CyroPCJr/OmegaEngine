#include "GameState.h"

#include <imgui.h>
#include <Physics/Inc/Particle.h>

using namespace Omega::Graphics;
using namespace Omega::Input;
using namespace Omega::Math;
using namespace Omega::Physics;

void GameState::Initialize()
{
	GraphicsSystem::Get()->get().SetClearColor(Colors::LightSlateGray);

	// Camera Settings
	mCamera.SetNearPlane(0.1f);
	mCamera.SetFarPlane(300.0f);
	mCamera.SetPosition({ 0.0f, 10.0f, -30.0f });
	mCamera.SetLookAt({ 0.0f, 0.0f, 0.0f });

	// The controls of the camera. The mouse only turns it while "Look" is down.
	mActions.Bind("MoveForward", KeyCode::W);
	mActions.Bind("MoveForward", KeyCode::S, -1.0f);
	mActions.Bind("MoveForward", GamePadAxis::LeftY);
	mActions.Bind("MoveRight", KeyCode::D);
	mActions.Bind("MoveRight", KeyCode::A, -1.0f);
	mActions.Bind("MoveRight", GamePadAxis::LeftX);
	mActions.Bind("Run", KeyCode::LSHIFT);
	mActions.Bind("Run", GamePadButton::LeftTrigger);
	mActions.Bind("Look", MouseButton::RBUTTON);
	mActions.Bind("LookRight", MouseAxis::X, 0.003f);
	mActions.Bind("LookDown", MouseAxis::Y, 0.003f);
	mActions.Bind("TurnRight", GamePadAxis::RightX);
	mActions.Bind("TurnDown", GamePadAxis::RightY, -1.0f);

	// Physics World settings
	mPhysicsSettings.gravity = { 0.0f, -9.8f, 0.0f };
	mPhysicsSettings.timeStep = 1.0f / 60.0f;
	mPhysicsSettings.drag = 0.3f;
	mPhysicsSettings.iterations = 1;
	mPhysicsWorld.Initilize(mPhysicsSettings);
	mPhysicsWorld.AddStaticPlane(Plane{ Vector3::YAxis, 0.0f });
	mPhysicsWorld.AddStaticOBB({ Quaternion::RotationAxis(Vector3::ZAxis, 10.0f * Constants::DegToRad), {5.0f, 4.0f, 0.0f}, { 4.0f, 0.5f,5.0f } });
	mPhysicsWorld.AddStaticOBB({ Quaternion::RotationAxis(Vector3::ZAxis, -10.0f * Constants::DegToRad), { -5.0f, 8.f, 0.0f}, { 4.0f, 0.2f,5.0f } });

	// Cloth settings
	Omega::Cloth::Settings clothSettings;
	clothSettings.path = "../../Assets/Textures/Brazil_flag.png";
	clothSettings.width = 20;
	clothSettings.height = 15;
	clothSettings.startPosition = { 10.0f, 20.0f,0.0f };
	mClothBrazilFlag.Initialize(clothSettings);
	clothSettings.path = "../../Assets/Textures/Canada_flag.jpg";
	clothSettings.startPosition = { -10.0f, 20.0f,0.0f };
	mClothCanadaFlag.Initialize(clothSettings);

	mVecFrames.reserve(mMaxFrameSize);
}

void GameState::Terminate()
{
	mClothCanadaFlag.Terminate();
	mClothBrazilFlag.Terminate();
	mPhysicsWorld.Clear();
}

void GameState::Update(float deltaTime)
{
	auto& inputSystem = InputSystem::Get()->get();
	const float moveDelta = (mActions.IsDown(inputSystem, "Run") ? 100.0f : 10.0f) * deltaTime;
	mCamera.Walk(mActions.GetValue(inputSystem, "MoveForward") * moveDelta);
	mCamera.Strafe(mActions.GetValue(inputSystem, "MoveRight") * moveDelta);

	const bool isLooking = mActions.IsDown(inputSystem, "Look");
	inputSystem.SetMouseRelativeMode(isLooking);
	if (isLooking)
	{
		mCamera.Yaw(mActions.GetValue(inputSystem, "LookRight"));
		mCamera.Pitch(mActions.GetValue(inputSystem, "LookDown"));
	}

	constexpr float kTurnSpeed = 1.5f; // radians per second
	mCamera.Yaw(mActions.GetValue(inputSystem, "TurnRight") * kTurnSpeed * deltaTime);
	mCamera.Pitch(mActions.GetValue(inputSystem, "TurnDown") * kTurnSpeed * deltaTime);

	mPhysicsWorld.Update(deltaTime);
	mClothBrazilFlag.Update(deltaTime);
	mClothCanadaFlag.Update(deltaTime);
}

void GameState::Render()
{
	mClothBrazilFlag.Render(mCamera);
	mClothCanadaFlag.Render(mCamera);
	mPhysicsWorld.DebugDraw();

	SimpleDraw::AddGroundPlane(50.0f);

	SimpleDraw::Render(mCamera);
}

void GameState::DebugUI()
{
	ImGui::Begin("Physics", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);
	float fps = ImGui::GetIO().Framerate; //Get frames
	const size_t frameSize = mVecFrames.size();
	if (frameSize > mMaxFrameSize) //Max seconds to show
	{
		for (size_t i = 1; i < frameSize; ++i)
		{
			mVecFrames[i - 1] = mVecFrames[i];
		}
		mVecFrames[frameSize - 1] = fps;
	}
	else
	{
		mVecFrames.push_back(fps);
	}
	ImGui::PlotLines("##Frames", mVecFrames.data(), static_cast<int>(mVecFrames.size()), 0, nullptr, 0.0f, 300.0f, ImVec2(250, 30));

	if (ImGui::Checkbox("Particles collide with each other", &mPhysicsSettings.particleCollision))
	{
		mPhysicsWorld.Initilize(mPhysicsSettings);
	}

	if (ImGui::Button("Particles!"))
	{
		UseRawParticles(1000);
	}

	if (ImGui::Button("Stick!"))
	{
		UseStickParticles(50);
	}

	if (ImGui::Button("Tetrahedron!"))
	{
		UseTetrahedronParticles(20);
	}

	if (ImGui::Button("Cube!"))
	{
		UseCubeParticles(20);
	}

	if (ImGui::Button("Ball and chains!"))
	{
		UseBallAndChains(1);
	}

	if (ImGui::Button("Rigid bodies!"))
	{
		UseRigidBodies(6);
	}

	static int clothMode = 0;
	ImGui::Separator();
	ImGui::Text("Cloth!");
	ImGui::RadioButton("Particles", &clothMode, 0); ImGui::SameLine();
	ImGui::RadioButton("Texture", &clothMode, 1);
	if (ImGui::Button("Show!"))
	{
		mClothBrazilFlag.SetShowCloth(true);
		mClothCanadaFlag.SetShowCloth(true);
		mClothBrazilFlag.SetShowTextureCloth(clothMode == 1);
		mClothCanadaFlag.SetShowTextureCloth(clothMode == 1);
	}
	ImGui::Separator();

	ImGui::End();
}

Particle& GameState::AddParticle(const Vector3& position)
{
	Particle& particle = mPhysicsWorld.GetParticleManager().AddParticle(position);
	particle.SetVelocity(mRandomHelper.RandomVector3({ -0.05f, 0.1f, -0.05f }, { 0.05f, 0.4f, 0.05f }));
	particle.radius = 0.1f;
	particle.bounce = 0.3f;
	return particle;
}

void GameState::AddSpring(Particle& particleA, Particle& particleB, float restLength)
{
	mPhysicsWorld.GetParticleManager().GetConstraints().push_back(std::make_unique<Spring>(&particleA, &particleB, restLength));
}

void GameState::ClearParticles()
{
	mClothBrazilFlag.SetShowCloth(false);
	mClothCanadaFlag.SetShowCloth(false);
	mPhysicsWorld.Clear(true);
}

void GameState::UseRawParticles(int count)
{
	ClearParticles();
	for (int i = 0; i < count; ++i)
	{
		AddParticle({ 0.0f, 5.0f, 0.0f });
	}
}

void GameState::UseStickParticles(int count)
{
	ClearParticles();
	for (int i = 0; i < count; ++i)
	{
		Particle& p1 = AddParticle({ 0.5f, 5.0f, 0.0f });
		Particle& p2 = AddParticle({ -0.5f, 5.0f, 0.0f });
		AddSpring(p1, p2);
	}
}

void GameState::UseTetrahedronParticles(int count)
{
	ClearParticles();
	for (int i = 0; i < count; ++i)
	{
		Particle& p1 = AddParticle({ -0.5f, 5.0f, 0.0f });
		Particle& p2 = AddParticle({ 0.0f, 5.0f, 1.0f });
		Particle& p3 = AddParticle({ 0.5f, 5.0f, 0.0f });
		Particle& p4 = AddParticle({ 0.0f, 6.0f, 0.0f });

		AddSpring(p1, p2, 1.0f);
		AddSpring(p2, p3, 1.0f);
		AddSpring(p3, p1, 1.0f);

		AddSpring(p1, p4, 1.0f);
		AddSpring(p2, p4, 1.0f);
		AddSpring(p3, p4, 1.0f);
	}
}

void GameState::UseCubeParticles(int count)
{
	ClearParticles();
	const float pos = 0.5f;
	for (int i = 0; i < count; ++i)
	{
		const Vector3 center{ static_cast<float>(i), 10.0f, static_cast<float>(i) };
		Particle& p1 = AddParticle(center + Vector3{ -pos, pos, pos });
		Particle& p2 = AddParticle(center + Vector3{ pos, pos, pos });
		Particle& p3 = AddParticle(center + Vector3{ -pos, pos, -pos });
		Particle& p4 = AddParticle(center + Vector3{ pos, pos, -pos });
		Particle& p5 = AddParticle(center + Vector3{ pos, -pos, -pos });
		Particle& p6 = AddParticle(center + Vector3{ -pos, -pos, -pos });
		Particle& p7 = AddParticle(center + Vector3{ pos, -pos, pos });
		Particle& p8 = AddParticle(center + Vector3{ -pos, -pos, pos });

		// Top
		AddSpring(p1, p2);
		AddSpring(p2, p4);
		AddSpring(p3, p4);
		AddSpring(p3, p1);

		// Bottom
		AddSpring(p5, p6);
		AddSpring(p6, p8);
		AddSpring(p7, p8);
		AddSpring(p7, p5);

		// Sides
		AddSpring(p1, p8);
		AddSpring(p2, p7);
		AddSpring(p3, p6);
		AddSpring(p4, p5);

		// Diagonals
		AddSpring(p1, p5);
		AddSpring(p3, p7);
		AddSpring(p2, p6);
		AddSpring(p4, p8);
	}
}

void GameState::UseBallAndChains(int count)
{
	const float restLength = 2.0f;
	ClearParticles();
	for (int i = 0; i < count; ++i)
	{
		Particle& p1 = AddParticle({ -0.5f, 15.0f, 0.0f });
		Particle& p2 = AddParticle({ 0.5f, 15.0f, 0.0f });
		Particle& p3 = AddParticle({ 1.0f, 15.0f, 0.0f });
		Particle& p4 = AddParticle({ 0.5f, 15.0f, 1.0f });
		Particle& p5 = AddParticle({ 0.0f, 15.0f, 0.0f });
		Particle& p6 = AddParticle({ 0.0f, 16.0f, 0.0f });
		p6.radius = 1.0f;

		mPhysicsWorld.GetParticleManager().GetConstraints().push_back(std::make_unique<Fixed>(&p1, p2.position));

		AddSpring(p1, p2, restLength);
		AddSpring(p2, p3, restLength);
		AddSpring(p3, p4, restLength);
		AddSpring(p4, p5, restLength);
		AddSpring(p5, p6, restLength);
	}
}

void GameState::UseRigidBodies(int rows)
{
	ClearParticles();

	// A wall in the shape of a pyramid
	constexpr float kSize = 0.8f;
	for (int row = 0; row < rows; ++row)
	{
		const int count = rows - row;
		for (int i = 0; i < count; ++i)
		{
			const float x = (static_cast<float>(i) - (0.5f * static_cast<float>(count - 1))) * kSize * 2.1f;
			const float y = kSize * (1.0f + (2.0f * static_cast<float>(row)));
			mPhysicsWorld.AddRigidBody(RigidBody::CreateBox({ Quaternion::Identity, { x, y, -10.0f }, Vector3(kSize) }, 1.0f));
		}
	}

	// A heavy ball that knocks it down, and others that roll on the boxes of the world
	RigidBody& ball = mPhysicsWorld.AddRigidBody(RigidBody::CreateSphere({ { 2.0f, 2.0f, -28.0f }, 1.2f }, 8.0f));
	ball.linearVelocity = { -1.0f, 4.0f, 14.0f };
	for (int i = 0; i < 4; ++i)
	{
		mPhysicsWorld.AddRigidBody(RigidBody::CreateSphere({ { -8.0f + static_cast<float>(i), 12.0f, static_cast<float>(i) }, 0.5f }, 1.0f));
	}
}

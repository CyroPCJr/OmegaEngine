#include "GameState.h"

using namespace Omega::Graphics;
using namespace Omega::Input;
using namespace Omega::Math;

void GameState::Initialize()
{
	GraphicsSystem::Get()->get().SetClearColor(Colors::LightGray);
	// Normalize vector mean vector lenght turn 1
	//NDC - Normalize Device Coordinate

	const Vector3 vertices[] =
	{
		{ 0.0f, 0.5f, 0.0f },
		{ 0.5f, -0.5f, 0.0f },
		{ -0.5f, -0.5f, 0.0f }
	};
	mMeshBuffer.Initialize(vertices, static_cast<unsigned int>(std::size(vertices)));

	const std::filesystem::path shaderPath = "../../Assets/Shaders/DoNothing.fx";
	mVertexShader.Initialize(shaderPath, VE_Position);
	mPixelShader.Initialize(shaderPath);
}

void GameState::Terminate()
{
	mPixelShader.Terminate();
	mVertexShader.Terminate();
	mMeshBuffer.Terminate();
}

void GameState::Update([[maybe_unused]] float deltaTime)
{
}

void GameState::Render()
{
	mVertexShader.Bind();
	mPixelShader.Bind();
	mMeshBuffer.Draw();

	// Add 04_HelloShapes project
	// Copy code from 03_HelloTriangle
	// Update to use DoSomething fx shaders
	// Update Vertex to have Color as well
	// Make sure inputLayout is initializes with correct description
	// Create multiple meshes and vertex buffers
	// - Draw a heart
	// - Draw a triforce (Zelda)
	// - Draw something with more than 5 triangles
	// Use input check so you can change between them
}

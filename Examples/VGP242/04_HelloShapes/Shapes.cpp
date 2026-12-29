#include "Shapes.h"

using namespace Omega::Graphics;
using namespace Omega::Math;

void Shapes::Initialize()
{
	GraphicsSystem::Get()->get().SetClearColor(Colors::LightGray);
	// Normalize vector mean vector lenght turn 1
	//NDC - Normalize Device Coordinate

	/*mVertices.emplace_back(Vertex{ Vector3{ 0.0f, 0.3f, 0.0f }, Color{Colors::Aqua} });
	mVertices.emplace_back(Vertex{ Vector3{ 0.3f, -0.3f, 0.0f }, Color{Colors::Green} });
	mVertices.emplace_back(Vertex{ Vector3{ -0.3f, -0.3f, 0.0f }, Color{Colors::Red} });*/

	mMeshBuffer.Initialize(mVertices.data(), static_cast<unsigned int>(mVertices.size()));

	const std::filesystem::path shaderPath = "../../Assets/Shaders/SimpleDoNothing.fx";
	mVertexShader.Initialize(shaderPath, VertexPC::Format);
	mPixelShader.Initialize(shaderPath);
}

void Shapes::Terminate()
{
	mPixelShader.Terminate();
	mVertexShader.Terminate();
	mMeshBuffer.Terminate();
}

void Shapes::Update([[maybe_unused]] float deltaTime)
{
}

void Shapes::Render()
{
	mVertexShader.Bind();
	mPixelShader.Bind();
	mMeshBuffer.Draw();
}

#include "Precompiled.h"
#include "SimpleDraw.h"

#include "Camera.h"
#include "VertexShader.h"
#include "PixelShader.h"
#include "ConstantBuffer.h"
#include "MeshBuffer.h"
#include "VertexTypes.h"
#include "GraphicsSystem.h"

using namespace Omega;
using namespace Omega::Math;
using namespace Omega::Graphics;

namespace
{
	class SimpleDrawRenderer
	{
	public:

		void Initialize(uint32_t maxVertexCount)
		{
			mVertexShader.Initialize("../../Assets/Shaders/SimpleDraw.fx", VertexPC::Format);
			mPixelShader.Initialize("../../Assets/Shaders/SimpleDraw.fx");
			mConstantBuffer.Initialize(sizeof(Matrix4));
			mMeshBuffer.Initialize<VertexPC>(nullptr, maxVertexCount, true);
		}

		void Terminate()
		{
			mVertexShader.Terminate();
			mPixelShader.Terminate();
			mConstantBuffer.Terminate();
			mMeshBuffer.Terminate();
		}

		void Render(const Camera& camera)
		{
			auto matView = camera.GetViewMatrix();
			auto matProj = camera.GetPerspectiveMatrix();
			const auto& transform = Math::Transpose(matView * matProj);
			mConstantBuffer.Update(&transform);
			mConstantBuffer.BindVS(0);

			mVertexShader.Bind();
			mPixelShader.Bind();

			//Draw 3D Lines
			DrawVertices(SimpleDraw::GetLineVertices(), MeshBuffer::Topology::Lines);

			//Draw 3D Filled
			DrawVertices(SimpleDraw::GetFaceVertices(), MeshBuffer::Topology::Triangles);

			//Draw 2D Lines
			const auto& system = GraphicsSystem::Get()->get();
			const float w = static_cast<float>(system.GetBackBufferWidth());
			const float h = static_cast<float>(system.GetBackBufferHeight());
			Math::Matrix4 screenToNDC
			{ { {
				2.0f / w, 0.0f, 0.0f, 0.0f,
				0.0f, -2.0f / h, 0.0f, 0.0f,
				0.0f, 0.0f, 1.0f, 0.0f,
				-1.0f, 1.0f, 0.0f, 1.0f
			} } };
			auto transposeNDC = Math::Transpose(screenToNDC); // moved to local variable
			mConstantBuffer.Update(&transposeNDC);
			mConstantBuffer.BindVS();

			DrawVertices(SimpleDraw::GetScreenLineVertices(), MeshBuffer::Topology::Lines);

			SimpleDraw::ClearBuffers();
		}

	private:
		void DrawVertices(std::span<const VertexPC> vertices, MeshBuffer::Topology topology)
		{
			mMeshBuffer.Update(vertices.data(), static_cast<uint32_t>(vertices.size()));
			mMeshBuffer.SetTopology(topology);
			mMeshBuffer.Draw();
		}

		MeshBuffer mMeshBuffer;
		VertexShader mVertexShader;
		PixelShader mPixelShader;
		ConstantBuffer mConstantBuffer;
	};

	std::unique_ptr<SimpleDrawRenderer> sRenderer{};
}

void SimpleDraw::StaticInitialize(uint32_t maxVertexCount)
{
	InitializeBuffers(maxVertexCount);
	sRenderer = std::make_unique<SimpleDrawRenderer>();
	sRenderer->Initialize(maxVertexCount);
}

void SimpleDraw::StaticTerminate()
{
	sRenderer->Terminate();
	sRenderer.reset();
	TerminateBuffers();
}

void SimpleDraw::Render(const Camera& camera)
{
	sRenderer->Render(camera);
}

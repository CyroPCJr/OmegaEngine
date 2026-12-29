#include "Precompiled.h"
#include "SimpleDraw.h"

#include "Camera.h"
#include "VertexShader.h"
#include "PixelShader.h"
#include "ConstantBuffer.h"
#include "FrameVertices.h"
#include "GpuContext.h"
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

		void Initialize()
		{
			mVertexShader.Initialize("../../Assets/Shaders/SimpleDraw.fx", VertexPC::Format);
			mPixelShader.Initialize("../../Assets/Shaders/SimpleDraw.fx");
			mConstantBuffer.Initialize(sizeof(Matrix4));
		}

		void Terminate()
		{
			mVertexShader.Terminate();
			mPixelShader.Terminate();
			mConstantBuffer.Terminate();
			mFrameVertices.Terminate();
		}

		void Render(const Camera& camera)
		{
			const auto lines = SimpleDraw::GetLineVertices();
			const auto faces = SimpleDraw::GetFaceVertices();
			const auto screenLines = SimpleDraw::GetScreenLineVertices();
			mVertices.assign(lines.begin(), lines.end());
			mVertices.insert(mVertices.end(), faces.begin(), faces.end());
			mVertices.insert(mVertices.end(), screenLines.begin(), screenLines.end());
			SimpleDraw::ClearBuffers();
			if (mVertices.empty())
			{
				return;
			}
			const uint32_t lineCount = static_cast<uint32_t>(lines.size());
			const uint32_t faceCount = static_cast<uint32_t>(faces.size());
			MeshBuffer& mesh = mFrameVertices.Update(mVertices);

			auto matView = camera.GetViewMatrix();
			auto matProj = camera.GetPerspectiveMatrix();
			const auto& transform = Math::Transpose(matView * matProj);
			mConstantBuffer.Update(&transform);
			mConstantBuffer.BindVS(0);

			mVertexShader.Bind();
			mPixelShader.Bind();

			//Draw 3D Lines
			mesh.SetTopology(MeshBuffer::Topology::Lines);
			mesh.Draw(0u, lineCount);

			//Draw 3D Filled
			mesh.SetTopology(MeshBuffer::Topology::Triangles);
			mesh.Draw(lineCount, faceCount);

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

			mesh.SetTopology(MeshBuffer::Topology::Lines);
			// All of them have the same depth, and the last one has to be visible
			GpuContext* context = GetGpuContext();
			context->useDepth = false;
			mesh.Draw(lineCount + faceCount, static_cast<uint32_t>(screenLines.size()));
			context->useDepth = true;
		}

	private:
		std::vector<VertexPC> mVertices;
		FrameVertices<VertexPC> mFrameVertices;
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
	sRenderer->Initialize();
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

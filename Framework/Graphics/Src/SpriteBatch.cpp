#include "Precompiled.h"
#include "SpriteBatch.h"

#include "GpuContext.h"
#include "GraphicsSystem.h"

using namespace Omega::Graphics;
using namespace Omega::Math;

void SpriteBatch::Initialize()
{
	mVertexShader.Initialize("../../Assets/Shaders/Sprite.fx", Vertex::Format);
	mPixelShader.Initialize("../../Assets/Shaders/Sprite.fx");
	mTransformBuffer.Initialize();
	mBlendState.Initialize(BlendState::Mode::AlphaBlending);
}

void SpriteBatch::Terminate()
{
	mBlendState.Terminate();
	mTransformBuffer.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
	mFrameVertices.Terminate();
}

void SpriteBatch::Add(SDL_GPUTexture* texture, const std::array<Vertex, 4>& corners)
{
	if (mGroups.empty() || mGroups.back().texture != texture)
	{
		mGroups.push_back({ texture, static_cast<uint32_t>(mVertices.size()), 0u });
	}
	for (const size_t corner : { 0, 1, 2, 0, 2, 3 })
	{
		mVertices.push_back(corners[corner]);
	}
	mGroups.back().vertexCount += 6u;
}

void SpriteBatch::Render()
{
	GpuContext* context = GetGpuContext();
	if (context == nullptr || mGroups.empty())
	{
		return;
	}

	const auto& graphics = GraphicsSystem::Get()->get();
	const Matrix4 screenToNDC
	{ { {
		2.0f / static_cast<float>(graphics.GetBackBufferWidth()), 0.0f, 0.0f, 0.0f,
		0.0f, -2.0f / static_cast<float>(graphics.GetBackBufferHeight()), 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		-1.0f, 1.0f, 0.0f, 1.0f
	} } };
	mTransformBuffer.Update(Transpose(screenToNDC));
	mTransformBuffer.BindVS();
	mVertexShader.Bind();
	mPixelShader.Bind();
	mBlendState.Bind();

	SDL_GPUSampler* sampler = std::exchange(context->pixelStage.samplers[0], nullptr); // the default is linear
	const auto cullMode = std::exchange(context->cullMode, RasterizerState::CullMode::None); // a flip turns the triangles around
	const auto fillMode = std::exchange(context->fillMode, RasterizerState::FillMode::Solid);
	context->useDepth = false;

	const MeshBuffer& mesh = mFrameVertices.Update(mVertices);
	for (const Group& group : mGroups)
	{
		context->pixelStage.textures[0] = group.texture;
		mesh.Draw(group.firstVertex, group.vertexCount);
	}

	context->useDepth = true;
	context->fillMode = fillMode;
	context->cullMode = cullMode;
	context->pixelStage.samplers[0] = sampler;
	context->pixelStage.textures[0] = nullptr;
	BlendState::ClearState();
	mGroups.clear();
	mVertices.clear();
}

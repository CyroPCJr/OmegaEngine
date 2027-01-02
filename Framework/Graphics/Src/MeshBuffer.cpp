#include "Precompiled.h"
#include "MeshBuffer.h"

#include "GpuContext.h"

using namespace Omega;
using namespace Omega::Graphics;

namespace
{
	SDL_GPUBuffer* CreateBuffer(GpuContext& context, SDL_GPUBufferUsageFlags usage, const void* data, uint32_t size)
	{
		const SDL_GPUBufferCreateInfo info{ usage, size, 0 };
		SDL_GPUBuffer* buffer = SDL_CreateGPUBuffer(context.GetDevice(), &info);
		if (buffer == nullptr)
		{
			LogGpuError("Failed to create a buffer");
		}
		else if (data != nullptr)
		{
			context.UploadBuffer(buffer, data, size);
		}
		return buffer;
	}
}

void MeshBuffer::Initialize(const void* vertices, unsigned int vertexSize, unsigned int vertexCount, const uint32_t* indices, unsigned int indexCount, bool dynamic)
{
	mIndiceCount = indexCount;
	mVertexSize = vertexSize;
	mVertexCount = vertexCount;
	mMaxVertexCount = vertexCount;

	GpuContext* context = GetGpuContext();
	if (context == nullptr || vertexCount == 0)
	{
		return;
	}

	const uint32_t size = vertexCount * vertexSize;
	mVertexBuffer = CreateBuffer(*context, SDL_GPU_BUFFERUSAGE_VERTEX, vertices, size);
	if (dynamic)
	{
		const SDL_GPUTransferBufferCreateInfo info{ SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, size, 0 };
		mTransferBuffer = SDL_CreateGPUTransferBuffer(context->GetDevice(), &info);
	}
	if (indices && indexCount > 0)
	{
		mIndexBuffer = CreateBuffer(*context, SDL_GPU_BUFFERUSAGE_INDEX, indices, indexCount * static_cast<uint32_t>(sizeof(uint32_t)));
	}
}

void MeshBuffer::SetTopology(Topology topology)
{
	mTopology = topology;
}

void MeshBuffer::Update(const void* vertexData, uint32_t numVertices)
{
	OMEGAASSERT(mTransferBuffer != nullptr, "[MeshBuffer] Only a dynamic buffer can be updated.");
	OMEGAASSERT(numVertices <= mMaxVertexCount, "[MeshBuffer] Too many vertices: %u of %u", numVertices, mMaxVertexCount);
	mVertexCount = std::min(numVertices, mMaxVertexCount);

	GpuContext* context = GetGpuContext();
	if (context != nullptr && mVertexBuffer != nullptr && mVertexCount > 0)
	{
		context->UploadBuffer(mVertexBuffer, vertexData, mVertexCount * mVertexSize, mTransferBuffer);
	}
}

void MeshBuffer::Terminate()
{
	if (mVertexBuffer == nullptr)
	{
		return;
	}
	if (GpuContext* context = GetGpuContext())
	{
		SDL_ReleaseGPUBuffer(context->GetDevice(), mVertexBuffer);
		SDL_ReleaseGPUBuffer(context->GetDevice(), mIndexBuffer);
		SDL_ReleaseGPUTransferBuffer(context->GetDevice(), mTransferBuffer);
	}
	mVertexBuffer = nullptr;
	mIndexBuffer = nullptr;
	mTransferBuffer = nullptr;
}

void MeshBuffer::Draw() const
{
	if (GpuContext* context = GetGpuContext())
	{
		context->Draw({ mVertexBuffer, mIndexBuffer, mVertexSize, 0, mIndexBuffer != nullptr ? mIndiceCount : mVertexCount, mTopology });
	}
}

void MeshBuffer::Draw(uint32_t firstVertex, uint32_t vertexCount) const
{
	OMEGAASSERT(firstVertex + vertexCount <= mVertexCount, "[MeshBuffer] There are only %u vertices.", mVertexCount);
	if (GpuContext* context = GetGpuContext())
	{
		context->Draw({ mVertexBuffer, nullptr, mVertexSize, firstVertex, vertexCount, mTopology });
	}
}

void MeshBuffer::DrawIndices(uint32_t firstIndex, uint32_t indexCount) const
{
	OMEGAASSERT(firstIndex + indexCount <= mIndiceCount, "[MeshBuffer] There are only %u indices.", mIndiceCount);
	if (GpuContext* context = GetGpuContext(); context != nullptr && mIndexBuffer != nullptr)
	{
		context->Draw({ mVertexBuffer, mIndexBuffer, mVertexSize, firstIndex, indexCount, mTopology });
	}
}

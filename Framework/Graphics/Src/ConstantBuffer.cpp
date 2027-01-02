#include "Precompiled.h"
#include "ConstantBuffer.h"

#include "GpuContext.h"

#include <cstring>

using namespace Omega;
using namespace Omega::Graphics;

ConstantBuffer::~ConstantBuffer()
{
	OMEGAASSERT(mSize == 0, "[ConstantBuffer] Constant buffer not released.");
}

void ConstantBuffer::Initialize(uint32_t size)
{
	OMEGAASSERT(size > 0u && size <= GpuContext::MAX_STORAGE_SIZE, "[ConstantBuffer] Invalid size: %u", size);
	mSize = size;
	if (size <= MAX_UNIFORM_SIZE)
	{
		mData.resize(size);
	}
	else if (GpuContext* context = GetGpuContext())
	{
		mStorage = context->CreateStorage(size);
		const SDL_GPUTransferBufferCreateInfo info{ SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, size, 0 };
		mTransferBuffer = SDL_CreateGPUTransferBuffer(context->GetDevice(), &info);
	}
}

void ConstantBuffer::Terminate()
{
	if (mSize == 0)
	{
		return;
	}
	if (GpuContext* context = GetGpuContext())
	{
		context->Release(this);
		SDL_ReleaseGPUBuffer(context->GetDevice(), mStorage);
		SDL_ReleaseGPUTransferBuffer(context->GetDevice(), mTransferBuffer);
	}
	mStorage = nullptr;
	mTransferBuffer = nullptr;
	mData.clear();
	mSize = 0;
}

void ConstantBuffer::BindVS(uint32_t slot) const
{
	if (GpuContext* context = GetGpuContext())
	{
		context->vertexStage.constantBuffers.at(slot) = this;
	}
}

void ConstantBuffer::BindPS(uint32_t slot) const
{
	if (GpuContext* context = GetGpuContext())
	{
		context->pixelStage.constantBuffers.at(slot) = this;
	}
}

void ConstantBuffer::Update(const void* data, uint32_t size) const
{
	OMEGAASSERT(size <= mSize, "[ConstantBuffer] Too much data: %u of %u", size, mSize);
	size = std::min(size, mSize);
	if (size == 0) return;

	if (!mData.empty())
	{
		std::memcpy(mData.data(), data, size);
	}
	else if (GpuContext* context = GetGpuContext(); context != nullptr && mStorage != nullptr)
	{
		context->UploadBuffer(mStorage, data, size, mTransferBuffer);
	}
}

#include "Precompiled.h"
#include "ConstantBuffer.h"

#include "GpuContext.h"

#include <cstring>

using namespace Omega;
using namespace Omega::Graphics;

ConstantBuffer::~ConstantBuffer()
{
	OMEGAASSERT(mData.empty(), "[ConstantBuffer] Constant buffer not released.");
}

void ConstantBuffer::Initialize(uint32_t size)
{
	// The largest that SDL accepts in Vulkan
	OMEGAASSERT(size > 0u && size <= 4096u, "[ConstantBuffer] Invalid size: %u", size);
	mData.resize(size);
}

void ConstantBuffer::Terminate()
{
	if (mData.empty())
	{
		return;
	}
	if (GpuContext* context = GetGpuContext())
	{
		context->Release(this);
	}
	mData.clear();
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

void ConstantBuffer::Update(const void* data) const
{
	std::memcpy(mData.data(), data, mData.size());
}

#include "Precompiled.h"
#include "Sampler.h"

#include "GpuContext.h"

using namespace Omega::Graphics;

namespace
{
	SDL_GPUSamplerAddressMode GetAddressMode(Sampler::AddressMode mode)
	{
		switch (mode)
		{
		case Sampler::AddressMode::Mirror: return SDL_GPU_SAMPLERADDRESSMODE_MIRRORED_REPEAT;
		case Sampler::AddressMode::Wrap: return SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
		case Sampler::AddressMode::Border:
		case Sampler::AddressMode::Clamp: break;
		}
		return SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
	}
}

Sampler::~Sampler()
{
	OMEGAASSERT(mSampler == nullptr, "[Sampler] Sampler not released.");
}

void Sampler::Initialize(Filter filter, AddressMode addressMode)
{
	GpuContext* context = GetGpuContext();
	if (context == nullptr)
	{
		return;
	}

	const bool isPoint = filter == Filter::Point;
	SDL_GPUSamplerCreateInfo info{};
	info.min_filter = isPoint ? SDL_GPU_FILTER_NEAREST : SDL_GPU_FILTER_LINEAR;
	info.mag_filter = info.min_filter;
	info.mipmap_mode = isPoint ? SDL_GPU_SAMPLERMIPMAPMODE_NEAREST : SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
	info.address_mode_u = GetAddressMode(addressMode);
	info.address_mode_v = info.address_mode_u;
	info.address_mode_w = info.address_mode_u;
	info.enable_anisotropy = filter == Filter::Anisotropic;
	info.max_anisotropy = 16.0f;
	info.max_lod = 1000.0f; // every mipmap

	mSampler = SDL_CreateGPUSampler(context->GetDevice(), &info);
	if (mSampler == nullptr)
	{
		LogGpuError("Failed to create a sampler");
	}
}

void Sampler::Terminate()
{
	if (mSampler == nullptr)
	{
		return;
	}
	if (GpuContext* context = GetGpuContext())
	{
		context->Release(mSampler);
	}
	mSampler = nullptr;
}

void Sampler::BindPS(uint32_t slot) const
{
	if (GpuContext* context = GetGpuContext())
	{
		context->pixelStage.samplers.at(slot) = mSampler;
	}
}

void Sampler::BindVS(uint32_t slot) const
{
	if (GpuContext* context = GetGpuContext())
	{
		context->vertexStage.samplers.at(slot) = mSampler;
	}
}

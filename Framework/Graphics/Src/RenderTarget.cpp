#include "Precompiled.h"
#include "RenderTarget.h"

#include "GpuContext.h"

using namespace Omega::Graphics;

namespace
{
	SDL_GPUTextureFormat GetTextureFormat(RenderTarget::Format format)
	{
		// The shaders write and read floats. Integer textures do not allow that, so 32 bits also mean float.
		switch (format)
		{
		case RenderTarget::Format::RGBA_U8: return SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
		case RenderTarget::Format::RGBA_F16: return SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
		case RenderTarget::Format::RGBA_U32: return SDL_GPU_TEXTUREFORMAT_R32G32B32A32_FLOAT;
		case RenderTarget::Format::R_F16: return SDL_GPU_TEXTUREFORMAT_R16_FLOAT;
		case RenderTarget::Format::R_S32: return SDL_GPU_TEXTUREFORMAT_R32_FLOAT;
		}
		OMEGAASSERT(false, "[RenderTarget] Unsupported format %d.", static_cast<int>(format));
		return SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
	}
}

RenderTarget::~RenderTarget()
{
	OMEGAASSERT(mTexture == nullptr, "[RenderTarget] Render target not released.");
}

bool RenderTarget::Initialize(uint32_t width, uint32_t height, Format format)
{
	GpuContext* context = GetGpuContext();
	if (context == nullptr)
	{
		return false;
	}
	Terminate();
	mFormat = format;

	SDL_GPUTextureCreateInfo info{};
	info.type = SDL_GPU_TEXTURETYPE_2D;
	info.format = GetTextureFormat(format);
	info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
	info.width = width;
	info.height = height;
	info.layer_count_or_depth = 1;
	info.num_levels = 1;
	mTexture = SDL_CreateGPUTexture(context->GetDevice(), &info);

	info.format = context->GetDepthFormat();
	info.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
	mDepthTexture = SDL_CreateGPUTexture(context->GetDevice(), &info);
	if (mTexture == nullptr || mDepthTexture == nullptr)
	{
		LogGpuError("Failed to create a render target");
		Terminate();
		return false;
	}
	return true;
}

void RenderTarget::Terminate()
{
	if (mTexture == nullptr && mDepthTexture == nullptr)
	{
		return;
	}
	if (GpuContext* context = GetGpuContext())
	{
		context->Release(mTexture);
		context->Release(mDepthTexture);
	}
	mTexture = nullptr;
	mDepthTexture = nullptr;
}

void RenderTarget::BeginRender(const Color& clearColor)
{
	if (GpuContext* context = GetGpuContext(); context != nullptr && mTexture != nullptr)
	{
		const SDL_FColor color{ clearColor.x, clearColor.y, clearColor.z, clearColor.w };
		context->PushTarget({ mTexture, mDepthTexture, GetTextureFormat(mFormat) }, color);
	}
}

void RenderTarget::EndRender()
{
	if (GpuContext* context = GetGpuContext(); context != nullptr && mTexture != nullptr)
	{
		context->PopTarget();
	}
}

void RenderTarget::SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
{
	if (GpuContext* context = GetGpuContext(); context != nullptr && mTexture != nullptr)
	{
		context->SetViewport({ static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), 0.0f, 1.0f });
	}
}

void RenderTarget::BindPS(uint32_t slot)
{
	if (GpuContext* context = GetGpuContext())
	{
		context->pixelStage.textures.at(slot) = mTexture;
	}
}

void RenderTarget::UnBindPS(uint32_t slot)
{
	if (GpuContext* context = GetGpuContext())
	{
		context->pixelStage.textures.at(slot) = nullptr;
	}
}

#include "Precompiled.h"
#include "GraphicsSystem.h"

#include "GpuContext.h"

#include <SDL3/SDL.h>

#include <cstring>

using namespace Omega;
using namespace Omega::Graphics;

namespace
{
	std::unique_ptr<GraphicsSystem> sGraphicsSystem;
}

GpuContext* Omega::Graphics::GetGpuContext()
{
	OMEGAASSERT(sGraphicsSystem != nullptr, "[GraphicsSystem] No system registered.");
	return sGraphicsSystem != nullptr ? sGraphicsSystem->mContext.get() : nullptr;
}

bool GraphicsSystem::StaticInitialize(Core::Window& window, bool fullscreen)
{
	OMEGAASSERT(sGraphicsSystem == nullptr, "[GraphicsSystem] System already initialized!");
	sGraphicsSystem = std::make_unique<GraphicsSystem>();
	if (!sGraphicsSystem->Initialize(window, fullscreen))
	{
		StaticTerminate();
		return false;
	}
	return true;
}

void GraphicsSystem::StaticTerminate()
{
	if (sGraphicsSystem != nullptr)
	{
		sGraphicsSystem->Terminate();
		sGraphicsSystem.reset();
	}
}

std::optional<std::reference_wrapper<GraphicsSystem>> GraphicsSystem::Get()
{
	OMEGAASSERT(sGraphicsSystem != nullptr, "[GraphicsSystem] No system registered.");
	if (sGraphicsSystem)
	{
		return std::reference_wrapper<GraphicsSystem>(*sGraphicsSystem);
	}
	return std::nullopt;
}

GraphicsSystem::GraphicsSystem() = default;

GraphicsSystem::~GraphicsSystem()
{
	OMEGAASSERT(mDevice == nullptr, "[GraphicsSystem] Terminate() must be called to clean up!");
}

bool GraphicsSystem::Initialize(Core::Window& window, bool fullscreen)
{
	SDL_GPUShaderFormat shaderFormats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL;
#if defined(_WIN32)
	shaderFormats |= SDL_GPU_SHADERFORMAT_DXBC;
#endif
#if defined(_DEBUG)
	constexpr bool debugMode = true;
#else
	constexpr bool debugMode = false;
#endif

	mDevice = SDL_CreateGPUDevice(shaderFormats, debugMode, nullptr);
	if (mDevice == nullptr)
	{
		return LogGpuError("Failed to use the GPU");
	}
	SDL_Log("[Graphics] Drawing with %s", SDL_GetGPUDeviceDriver(mDevice));

	if (!SDL_ClaimWindowForGPUDevice(mDevice, window.GetWindow()))
	{
		return LogGpuError("Failed to draw to the window");
	}
	mWindow = window.GetWindow();

	mContext = std::make_unique<GpuContext>();
	if (!mContext->Initialize(mDevice))
	{
		return false;
	}

	if (fullscreen)
	{
		SDL_SetWindowFullscreen(mWindow, true);
	}
	return ResizeBackBuffer();
}

void GraphicsSystem::Terminate()
{
	if (mDevice == nullptr)
	{
		return;
	}

	if (mContext != nullptr)
	{
		mContext->Terminate();
		mContext.reset();
	}
	ReleaseBackBuffer();
	if (mWindow != nullptr)
	{
		SDL_ReleaseWindowFromGPUDevice(mDevice, std::exchange(mWindow, nullptr));
	}
	SDL_DestroyGPUDevice(std::exchange(mDevice, nullptr));
}

void GraphicsSystem::BeginRender(Core::FpsHelper& funcBeginFrame)
{
	funcBeginFrame.BeginFrame();
	if (!ResizeBackBuffer() || !mContext->BeginFrame())
	{
		return;
	}
	const SDL_FColor clearColor{ mClearColor.x, mClearColor.y, mClearColor.z, mClearColor.w };
	mContext->SetTarget({ mBackBuffer, mDepthBuffer, BACK_BUFFER_FORMAT }, &clearColor);
}

void GraphicsSystem::EndRender(Core::FpsHelper& funcEndFrame)
{
	funcEndFrame.EndFrame();
	Present();
	mContext->EndFrame();
}

void GraphicsSystem::Present()
{
	SDL_GPUCommandBuffer* commands = GetCommands();
	if (commands == nullptr)
	{
		return;
	}

	// There is no texture while the window is minimized
	SDL_GPUTexture* target = nullptr;
	uint32_t width = 0;
	uint32_t height = 0;
	if (!SDL_WaitAndAcquireGPUSwapchainTexture(commands, mWindow, &target, &width, &height))
	{
		LogGpuError("Failed to get the image of the window");
	}
	if (target == nullptr)
	{
		return;
	}

	SDL_GPUBlitInfo blit{};
	blit.source.texture = mBackBuffer;
	blit.source.w = mWidth;
	blit.source.h = mHeight;
	blit.destination.texture = target;
	blit.destination.w = width;
	blit.destination.h = height;
	blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
	blit.filter = SDL_GPU_FILTER_LINEAR; // the size only differs in the frame of a resize
	SDL_BlitGPUTexture(commands, &blit);
}

void GraphicsSystem::ResetRenderTarget()
{
	mContext->SetTarget({ mBackBuffer, mDepthBuffer, BACK_BUFFER_FORMAT });
}

void GraphicsSystem::ToggleFullscreen()
{
	const bool fullscreen = (SDL_GetWindowFlags(mWindow) & SDL_WINDOW_FULLSCREEN) != 0;
	SDL_SetWindowFullscreen(mWindow, !fullscreen);
}

void GraphicsSystem::SetVSync(bool vSync)
{
	SDL_GPUPresentMode mode = SDL_GPU_PRESENTMODE_VSYNC;
	if (!vSync)
	{
		// Not every system has them
		for (const SDL_GPUPresentMode candidate : { SDL_GPU_PRESENTMODE_MAILBOX, SDL_GPU_PRESENTMODE_IMMEDIATE })
		{
			if (SDL_WindowSupportsGPUPresentMode(mDevice, mWindow, candidate))
			{
				mode = candidate;
			}
		}
	}
	SDL_SetGPUSwapchainParameters(mDevice, mWindow, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode);
}

SDL_GPUCommandBuffer* GraphicsSystem::GetCommands()
{
	return mContext->GetCommands();
}

std::vector<uint32_t> GraphicsSystem::ReadBackBuffer() const
{
	const SDL_GPUTransferBufferCreateInfo info{ SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, mWidth * mHeight * 4, 0 };
	SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(mDevice, &info);
	SDL_GPUCommandBuffer* commands = transfer != nullptr ? SDL_AcquireGPUCommandBuffer(mDevice) : nullptr;
	SDL_GPUFence* fence = nullptr;
	if (commands != nullptr)
	{
		SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(commands);
		SDL_GPUTextureRegion source{};
		source.texture = mBackBuffer;
		source.w = mWidth;
		source.h = mHeight;
		source.d = 1;
		SDL_GPUTextureTransferInfo destination{};
		destination.transfer_buffer = transfer;
		SDL_DownloadFromGPUTexture(copy, &source, &destination);
		SDL_EndGPUCopyPass(copy);
		fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
	}

	std::vector<uint32_t> pixels;
	const bool isReady = fence != nullptr && SDL_WaitForGPUFences(mDevice, true, &fence, 1);
	if (const void* mapped = isReady ? SDL_MapGPUTransferBuffer(mDevice, transfer, false) : nullptr)
	{
		pixels.resize(static_cast<size_t>(mWidth) * mHeight);
		std::memcpy(pixels.data(), mapped, pixels.size() * sizeof(uint32_t));
		// From BGRA to RGBA
		for (uint32_t& pixel : pixels)
		{
			pixel = (pixel & 0xff00ff00u) | ((pixel & 0x00ff0000u) >> 16) | ((pixel & 0x000000ffu) << 16);
		}
		SDL_UnmapGPUTransferBuffer(mDevice, transfer);
	}
	else
	{
		LogGpuError("Failed to read the back buffer");
	}
	SDL_ReleaseGPUFence(mDevice, fence);
	SDL_ReleaseGPUTransferBuffer(mDevice, transfer);
	return pixels;
}

bool GraphicsSystem::ResizeBackBuffer()
{
	int windowWidth = 0;
	int windowHeight = 0;
	SDL_GetWindowSizeInPixels(mWindow, &windowWidth, &windowHeight);
	const uint32_t width = static_cast<uint32_t>(std::max(windowWidth, 1));
	const uint32_t height = static_cast<uint32_t>(std::max(windowHeight, 1));
	if (mBackBuffer != nullptr && mDepthBuffer != nullptr && width == mWidth && height == mHeight)
	{
		return true;
	}

	ReleaseBackBuffer();
	mWidth = width;
	mHeight = height;

	SDL_GPUTextureCreateInfo info{};
	info.type = SDL_GPU_TEXTURETYPE_2D;
	info.format = BACK_BUFFER_FORMAT;
	info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
	info.width = width;
	info.height = height;
	info.layer_count_or_depth = 1;
	info.num_levels = 1;
	mBackBuffer = SDL_CreateGPUTexture(mDevice, &info);

	info.format = mContext->GetDepthFormat();
	info.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
	mDepthBuffer = SDL_CreateGPUTexture(mDevice, &info);
	return (mBackBuffer != nullptr && mDepthBuffer != nullptr) || LogGpuError("Failed to create the back buffer");
}

void GraphicsSystem::ReleaseBackBuffer()
{
	SDL_ReleaseGPUTexture(mDevice, std::exchange(mDepthBuffer, nullptr));
	SDL_ReleaseGPUTexture(mDevice, std::exchange(mBackBuffer, nullptr));
}

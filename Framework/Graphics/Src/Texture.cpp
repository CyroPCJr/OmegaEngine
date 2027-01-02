#include "Precompiled.h"
#include "Texture.h"

#include "GpuContext.h"

#include <SDL3/SDL.h>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_NO_STDIO
#include <stb_image.h>

using namespace Omega::Graphics;

Texture::Texture(const std::filesystem::path& fileName)
{
	GpuContext* context = GetGpuContext();
	if (context == nullptr)
	{
		return;
	}

	// SDL reads the path as UTF-8 on every system
	const std::u8string path = fileName.u8string();
	const char* name = reinterpret_cast<const char*>(path.c_str());

	size_t fileSize = 0;
	void* file = SDL_LoadFile(name, &fileSize);
	if (file == nullptr)
	{
		LogGpuError("Failed to load a texture");
		return;
	}

	int width = 0;
	int height = 0;
	stbi_uc* pixels = stbi_load_from_memory(static_cast<const stbi_uc*>(file), static_cast<int>(fileSize), &width, &height, nullptr, STBI_rgb_alpha);
	SDL_free(file);
	if (pixels == nullptr)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[Texture] Failed to read %s: %s", name, stbi_failure_reason());
		return;
	}

	mTexture.reset(context->CreateTexture(pixels, static_cast<uint32_t>(width), static_cast<uint32_t>(height), true));
	stbi_image_free(pixels);
	if (mTexture != nullptr)
	{
		mWidth = static_cast<uint32_t>(width);
		mHeight = static_cast<uint32_t>(height);
	}
}

Texture::Texture(std::span<const uint32_t> pixels, uint32_t width, uint32_t height)
{
	OMEGAASSERT(pixels.size() == static_cast<size_t>(width) * height, "Texture -- Wrong number of pixels: %zu", pixels.size());
	GpuContext* context = GetGpuContext();
	if (context == nullptr || pixels.empty())
	{
		return;
	}

	mTexture.reset(context->CreateTexture(pixels.data(), width, height, false));
	if (mTexture != nullptr)
	{
		mWidth = width;
		mHeight = height;
	}
}

void Texture::Deleter::operator()(SDL_GPUTexture* texture) const noexcept
{
	if (GpuContext* context = GetGpuContext())
	{
		context->Release(texture);
	}
}

void Texture::BindPS(uint32_t slot) const
{
	if (GpuContext* context = GetGpuContext())
	{
		context->pixelStage.textures.at(slot) = mTexture.get();
	}
}

void Texture::BindVS(uint32_t slot) const
{
	if (GpuContext* context = GetGpuContext())
	{
		context->vertexStage.textures.at(slot) = mTexture.get();
	}
}

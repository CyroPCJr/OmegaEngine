#pragma once

#include "Common.h"

struct SDL_GPUTexture;

namespace Omega::Graphics
{

	class Texture final
	{
	public:
		
		// Reads PNG, JPG, BMP, TGA and the other formats of stb_image. When the file cannot be read,
		// the reason is logged and the texture is black.
		explicit Texture(const std::filesystem::path& fileName);
		// From pixels in the order red, green, blue and alpha, with red in the lowest byte
		Texture(std::span<const uint32_t> pixels, uint32_t width, uint32_t height);
		~Texture() noexcept = default;

		Texture(const Texture&) = delete;
		Texture& operator=(const Texture&) = delete;

		Texture(Texture&&) = default;
		Texture& operator=(Texture&&) = default;

		void BindPS(uint32_t slot = 0u) const;
		void BindVS(uint32_t slot = 0u) const;

		constexpr uint32_t GetWidth() const noexcept { return mWidth; }
		constexpr uint32_t GetHeight() const noexcept { return mHeight; }
		bool IsValid() const noexcept { return mTexture != nullptr; }
		SDL_GPUTexture* GetTexture() const noexcept { return mTexture.get(); }

	private:
		struct Deleter
		{
			void operator()(SDL_GPUTexture* texture) const noexcept;
		};

		std::unique_ptr<SDL_GPUTexture, Deleter> mTexture;
		uint32_t mWidth{ 0u };
		uint32_t mHeight{ 0u };
	};

}
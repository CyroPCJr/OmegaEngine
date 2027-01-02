#pragma once

#include "Colors.h"
#include "Common.h"

struct SDL_GPUTexture;

namespace Omega::Graphics
{

	class RenderTarget
	{
	public:
		enum class Format
		{
			RGBA_U8,
			RGBA_F16,
			RGBA_U32,
			R_F16,
			R_S32
		};

		RenderTarget() = default;
		~RenderTarget();

		RenderTarget(const RenderTarget&) = delete;
		RenderTarget& operator=(const RenderTarget&) = delete;

		// Returns false, and logs the reason, when it fails
		bool Initialize(uint32_t width, uint32_t height, Format format);
		void Terminate();

		// The draws go to this texture until EndRender, and then to where they went before. So one of them can be
		// drawn in the middle of another.
		void BeginRender(const Color& clearColor = { 0.5f, 0.5f, 0.5f, 1.0f });
		void EndRender();
		// Between them, the next draws go only to this part of the texture, in pixels
		void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height);

		void BindPS(uint32_t slot);
		void UnBindPS(uint32_t slot);

		// Also the ImTextureID for ImGui::Image
		SDL_GPUTexture* GetTexture() const { return mTexture; }

	private:
		SDL_GPUTexture* mTexture = nullptr;
		SDL_GPUTexture* mDepthTexture = nullptr;
		Format mFormat = Format::RGBA_U8;
	};
}
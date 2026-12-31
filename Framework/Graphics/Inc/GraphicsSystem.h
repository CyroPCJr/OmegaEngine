#pragma once

#include "Colors.h"

#include <SDL3/SDL_gpu.h>

namespace Omega::Core
{
	class FpsHelper;
	class Window;
}

namespace Omega::Graphics {

	class GpuContext;

	class GraphicsSystem final
	{
	public:
		// Returns false, and logs the reason, when the GPU cannot be used
		static bool StaticInitialize(Core::Window& window, bool fullscreen);
		static void StaticTerminate();
		static std::optional<std::reference_wrapper<GraphicsSystem>> Get();

	public:
		GraphicsSystem();
		~GraphicsSystem();

		GraphicsSystem(const GraphicsSystem&) = delete;
		GraphicsSystem& operator=(const GraphicsSystem&) = delete;

		GraphicsSystem(GraphicsSystem&&) = delete;
		GraphicsSystem& operator=(GraphicsSystem&&) = delete;

		bool Initialize(Core::Window& window, bool fullscreen);
		void Terminate();

		// The back buffer follows the size of the window at the start of each frame
		void BeginRender(Core::FpsHelper& funcBeginFrame);
		void EndRender(Core::FpsHelper& funcEndFrame);

		// Draws to the back buffer again, after a RenderTarget
		void ResetRenderTarget();

		void ToggleFullscreen();

		void SetClearColor(const Color& clearColor) noexcept { mClearColor = clearColor; }
		void SetVSync(bool vSync);

		// In pixels, which on some screens are more than the size of the window
		uint32_t GetBackBufferWidth() const noexcept { return mWidth; }
		uint32_t GetBackBufferHeight() const noexcept { return mHeight; }

		// Waits for the GPU and returns the last frame, as RGBA rows from the top. Meant for tests and screenshots.
		std::vector<uint32_t> ReadBackBuffer() const;

		// For code that calls SDL. Outside of BeginRender and EndRender there is no command buffer.
		// The same format as the windows in Metal, Direct3D 12 and Vulkan, so the debug UI can also draw in its own windows.
		static constexpr SDL_GPUTextureFormat BACK_BUFFER_FORMAT = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
		SDL_GPUDevice* GetDevice() const noexcept { return mDevice; }
		SDL_GPUTexture* GetBackBuffer() const noexcept { return mBackBuffer; }
		SDL_GPUCommandBuffer* GetCommands();

	private:
		friend GpuContext* GetGpuContext();

		bool ResizeBackBuffer();
		void ReleaseBackBuffer();
		void Present();

		SDL_Window* mWindow = nullptr;
		SDL_GPUDevice* mDevice = nullptr;
		std::unique_ptr<GpuContext> mContext;

		// The frame is drawn here and then copied to the window. This way it can also be read back,
		// and it has the same format on every system.
		SDL_GPUTexture* mBackBuffer = nullptr;
		SDL_GPUTexture* mDepthBuffer = nullptr;
		uint32_t mWidth = 0;
		uint32_t mHeight = 0;

		Color mClearColor{ Colors::White };
	};

}

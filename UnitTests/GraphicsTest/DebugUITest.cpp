#include <Core/Inc/Core.h>
#include <Graphics/Inc/DebugUI.h>
#include <gtest/gtest.h>
#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>

using namespace Omega;
using namespace Omega::Graphics;

namespace GraphicsTest
{
	constexpr uint32_t kWidth = 640;
	constexpr uint32_t kHeight = 360;

	// Draws to a texture and reads the pixels back
	class DebugUITest : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			ASSERT_TRUE(mWindow.Initialize("DebugUITest", kWidth, kHeight));
			// Dear ImGui has its own shaders in these formats
			mDevice = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXBC | SDL_GPU_SHADERFORMAT_MSL, false, nullptr);
			if (mDevice == nullptr)
			{
				// CI sets this variable where there must be a device, so that the test cannot be skipped there
				ASSERT_EQ(std::getenv("OMEGA_REQUIRE_GPU"), nullptr) << SDL_GetError();
				GTEST_SKIP() << "No GPU device: " << SDL_GetError();
			}

			SDL_GPUTextureCreateInfo textureInfo{};
			textureInfo.type = SDL_GPU_TEXTURETYPE_2D;
			textureInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
			textureInfo.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
			textureInfo.width = kWidth;
			textureInfo.height = kHeight;
			textureInfo.layer_count_or_depth = 1;
			textureInfo.num_levels = 1;
			mTarget = SDL_CreateGPUTexture(mDevice, &textureInfo);
			ASSERT_NE(mTarget, nullptr) << SDL_GetError();

			const SDL_GPUTransferBufferCreateInfo transferInfo{ SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, kWidth * kHeight * 4, 0 };
			mTransfer = SDL_CreateGPUTransferBuffer(mDevice, &transferInfo);
			ASSERT_NE(mTransfer, nullptr) << SDL_GetError();

			ASSERT_TRUE(DebugUI::StaticInitialize(mWindow, mDevice, textureInfo.format));
		}

		void TearDown() override
		{
			DebugUI::StaticTerminate();
			if (mDevice != nullptr)
			{
				SDL_ReleaseGPUTransferBuffer(mDevice, mTransfer);
				SDL_ReleaseGPUTexture(mDevice, mTarget);
				SDL_DestroyGPUDevice(mDevice);
			}
			mWindow.Terminate();
		}

		// Clears the texture to red, and then draws the counter over it
		void DrawFrame(int fps, std::vector<uint32_t>& pixels)
		{
			mWindow.ProcessMessage();
			SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(mDevice);
			ASSERT_NE(commands, nullptr) << SDL_GetError();

			SDL_GPUColorTargetInfo color{};
			color.texture = mTarget;
			color.clear_color = { 1.0f, 0.0f, 0.0f, 1.0f };
			color.load_op = SDL_GPU_LOADOP_CLEAR;
			color.store_op = SDL_GPU_STOREOP_STORE;
			SDL_EndGPURenderPass(SDL_BeginGPURenderPass(commands, &color, 1, nullptr));

			DebugUI::BeginRender();
			DebugUI::ShowFps(fps);
			DebugUI::EndRender(commands, mTarget);

			SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(commands);
			SDL_GPUTextureRegion source{};
			source.texture = mTarget;
			source.w = kWidth;
			source.h = kHeight;
			source.d = 1;
			SDL_GPUTextureTransferInfo destination{};
			destination.transfer_buffer = mTransfer;
			SDL_DownloadFromGPUTexture(copy, &source, &destination);
			SDL_EndGPUCopyPass(copy);

			SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
			ASSERT_NE(fence, nullptr) << SDL_GetError();
			ASSERT_TRUE(SDL_WaitForGPUFences(mDevice, true, &fence, 1)) << SDL_GetError();
			SDL_ReleaseGPUFence(mDevice, fence);

			const void* mapped = SDL_MapGPUTransferBuffer(mDevice, mTransfer, false);
			ASSERT_NE(mapped, nullptr) << SDL_GetError();
			pixels.resize(kWidth * kHeight);
			std::memcpy(pixels.data(), mapped, pixels.size() * sizeof(uint32_t));
			SDL_UnmapGPUTransferBuffer(mDevice, mTransfer);
		}

		// The window of the counter gets its final size in the second frame
		void Draw(int fps, std::vector<uint32_t>& pixels)
		{
			ASSERT_NO_FATAL_FAILURE(DrawFrame(fps, pixels));
			ASSERT_NO_FATAL_FAILURE(DrawFrame(fps, pixels));
		}

		Core::Window mWindow;
		SDL_GPUDevice* mDevice = nullptr;
		SDL_GPUTexture* mTarget = nullptr;
		SDL_GPUTransferBuffer* mTransfer = nullptr;
	};

	TEST_F(DebugUITest, ShowsTheFpsOnlyInTheTopLeftCorner)
	{
		std::vector<uint32_t> pixels;
		ASSERT_NO_FATAL_FAILURE(Draw(60, pixels));

		const uint32_t red = pixels.back();
		uint32_t right = 0;
		uint32_t bottom = 0;
		size_t changed = 0;
		for (uint32_t i = 0; i < pixels.size(); ++i)
		{
			if (pixels[i] != red)
			{
				right = std::max(right, i % kWidth);
				bottom = std::max(bottom, i / kWidth);
				++changed;
			}
		}

		EXPECT_GT(changed, 500u);
		EXPECT_LT(right, kWidth / 4);
		EXPECT_LT(bottom, kHeight / 4);
	}

	TEST_F(DebugUITest, ShowsTheCurrentNumber)
	{
		std::vector<uint32_t> first;
		std::vector<uint32_t> same;
		std::vector<uint32_t> other;
		ASSERT_NO_FATAL_FAILURE(Draw(60, first));
		ASSERT_NO_FATAL_FAILURE(Draw(60, same));
		ASSERT_NO_FATAL_FAILURE(Draw(75, other));

		EXPECT_EQ(first, same);
		EXPECT_NE(first, other);
	}
}

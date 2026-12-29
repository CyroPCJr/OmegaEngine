#include <GpuScene.h>
#include <gtest/gtest.h>

#include <array>
#include <cstdlib>
#include <cstring>

namespace GpuProofTest
{
	constexpr uint32_t WIDTH = 640;
	constexpr uint32_t HEIGHT = 360;

	// Draws the scene to a texture and reads the pixels back
	class GpuSceneTest : public ::testing::Test
	{
	protected:
		using Pixel = std::array<Uint8, 4>;

		void SetUp() override
		{
			ASSERT_TRUE(SDL_Init(SDL_INIT_VIDEO)) << SDL_GetError();
			mDevice = SDL_CreateGPUDevice(GpuScene::GetShaderFormats(), false, nullptr);
			if (mDevice == nullptr)
			{
				// CI sets this variable where there must be a device, so that the test cannot be skipped there
				ASSERT_EQ(std::getenv("OMEGA_REQUIRE_GPU"), nullptr) << SDL_GetError();
				GTEST_SKIP() << "No GPU device: " << SDL_GetError();
			}
			std::printf("GPU driver: %s\n", SDL_GetGPUDeviceDriver(mDevice));

			SDL_GPUTextureCreateInfo textureInfo{};
			textureInfo.type = SDL_GPU_TEXTURETYPE_2D;
			textureInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
			textureInfo.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
			textureInfo.width = WIDTH;
			textureInfo.height = HEIGHT;
			textureInfo.layer_count_or_depth = 1;
			textureInfo.num_levels = 1;
			mTarget = SDL_CreateGPUTexture(mDevice, &textureInfo);
			ASSERT_NE(mTarget, nullptr) << SDL_GetError();

			const SDL_GPUTransferBufferCreateInfo transferInfo{ SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, WIDTH * HEIGHT * 4, 0 };
			mTransfer = SDL_CreateGPUTransferBuffer(mDevice, &transferInfo);
			ASSERT_NE(mTransfer, nullptr) << SDL_GetError();

			ASSERT_TRUE(mScene.Initialize(mDevice, textureInfo.format));
		}

		void TearDown() override
		{
			mScene.Terminate();
			if (mDevice != nullptr)
			{
				SDL_ReleaseGPUTransferBuffer(mDevice, mTransfer);
				SDL_ReleaseGPUTexture(mDevice, mTarget);
				SDL_DestroyGPUDevice(mDevice);
			}
			SDL_Quit();
		}

		void Draw(float cubeAngle)
		{
			SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(mDevice);
			ASSERT_NE(commands, nullptr) << SDL_GetError();
			const bool drawn = mScene.Render(commands, mTarget, WIDTH, HEIGHT, cubeAngle);

			SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(commands);
			SDL_GPUTextureRegion source{};
			source.texture = mTarget;
			source.w = WIDTH;
			source.h = HEIGHT;
			source.d = 1;
			SDL_GPUTextureTransferInfo destination{};
			destination.transfer_buffer = mTransfer;
			SDL_DownloadFromGPUTexture(copy, &source, &destination);
			SDL_EndGPUCopyPass(copy);

			SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
			ASSERT_NE(fence, nullptr) << SDL_GetError();
			ASSERT_TRUE(SDL_WaitForGPUFences(mDevice, true, &fence, 1)) << SDL_GetError();
			SDL_ReleaseGPUFence(mDevice, fence);
			ASSERT_TRUE(drawn);

			const void* pixels = SDL_MapGPUTransferBuffer(mDevice, mTransfer, false);
			ASSERT_NE(pixels, nullptr) << SDL_GetError();
			mPixels.resize(WIDTH * HEIGHT);
			std::memcpy(mPixels.data(), pixels, mPixels.size() * sizeof(Pixel));
			SDL_UnmapGPUTransferBuffer(mDevice, mTransfer);
		}

		// Where a point of the scene is drawn: 60 degrees of vertical field of view, looking at +Z
		static uint32_t ToPixelIndex(float x, float y, float z)
		{
			const float scale = 0.5f * static_cast<float>(HEIGHT) * 1.7320508f / z;
			const auto pixelX = static_cast<uint32_t>(0.5f * static_cast<float>(WIDTH) + x * scale);
			const auto pixelY = static_cast<uint32_t>(0.5f * static_cast<float>(HEIGHT) - y * scale);
			return pixelY * WIDTH + pixelX;
		}

		void ExpectColor(float x, float y, float z, const Pixel& expected, int tolerance) const
		{
			const Pixel& actual = mPixels[ToPixelIndex(x, y, z)];
			for (size_t i = 0; i < 4; ++i)
			{
				EXPECT_NEAR(actual[i], expected[i], tolerance) << "channel " << i << " at " << x << ", " << y << ", " << z;
			}
		}

		SDL_GPUDevice* mDevice = nullptr;
		SDL_GPUTexture* mTarget = nullptr;
		SDL_GPUTransferBuffer* mTransfer = nullptr;
		GpuScene mScene;
		std::vector<Pixel> mPixels;
	};

	TEST_F(GpuSceneTest, TriangleBlendsTheColorsOfItsVertices)
	{
		ASSERT_NO_FATAL_FAILURE(Draw(0.0f));

		ExpectColor(0.0f, 0.0f, 6.0f, { 26, 26, 38, 255 }, 1); // background between the two objects
		ExpectColor(-2.0f, 0.9f, 6.0f, { 242, 6, 6, 255 }, 12); // red on top
		ExpectColor(-1.15f, -0.95f, 6.0f, { 6, 230, 19, 255 }, 12); // green on the right
		ExpectColor(-2.85f, -0.95f, 6.0f, { 6, 19, 230, 255 }, 12); // blue on the left
	}

	TEST_F(GpuSceneTest, CubeShowsTheImageUpright)
	{
		ASSERT_NO_FATAL_FAILURE(Draw(0.0f));

		const std::string path = std::string(SDL_GetBasePath()) + "../../Assets/Images/Sprites/flower.png";
		SDL_Surface* image = SDL_LoadPNG(path.c_str());
		ASSERT_NE(image, nullptr) << SDL_GetError();

		// Without rotation, the front face is at z = 5 and covers x from 1 to 3 and y from 1 to -1
		for (int row = 0; row < image->h; ++row)
		{
			for (int column = 0; column < image->w; ++column)
			{
				Pixel expected{};
				ASSERT_TRUE(SDL_ReadSurfacePixel(image, column, row, &expected[0], &expected[1], &expected[2], &expected[3]));
				const float u = (static_cast<float>(column) + 0.5f) / static_cast<float>(image->w);
				const float v = (static_cast<float>(row) + 0.5f) / static_cast<float>(image->h);
				ExpectColor(1.0f + 2.0f * u, 1.0f - 2.0f * v, 5.0f, expected, 1);
			}
		}
		SDL_DestroySurface(image);
	}

	TEST_F(GpuSceneTest, CubeHasNoHoles)
	{
		// These angles turn the top and the bottom of the cube to the camera
		for (const float angle : { 3.1415927f, -3.1415927f })
		{
			ASSERT_NO_FATAL_FAILURE(Draw(angle));
			const Pixel background = mPixels[ToPixelIndex(0.0f, 0.0f, 6.0f)];
			for (float y = -0.95f; y < 1.0f; y += 0.1f)
			{
				for (float x = -0.95f; x < 1.0f; x += 0.1f)
				{
					ASSERT_NE(mPixels[ToPixelIndex(2.0f + x, y, 5.0f)], background) << "angle " << angle << " at " << x << ", " << y;
				}
			}
		}
	}

	TEST_F(GpuSceneTest, CubeRotates)
	{
		ASSERT_NO_FATAL_FAILURE(Draw(0.0f));
		const std::vector<Pixel> before = mPixels;
		ASSERT_NO_FATAL_FAILURE(Draw(0.7f));
		ASSERT_NE(before, mPixels);
	}
}

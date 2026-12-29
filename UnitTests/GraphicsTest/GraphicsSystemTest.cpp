#include <Core/Inc/Core.h>
#include <Graphics/Inc/Graphics.h>
#include <gtest/gtest.h>
#include <SDL3/SDL.h>

#include <cstdlib>
#include <cstring>

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

namespace GraphicsTest
{
	// Draws frames with the classes of the engine and reads the back buffer
	class GraphicsSystemTest : public ::testing::Test
	{
	protected:
		using Pixel = std::array<uint8_t, 4>;

		static constexpr uint32_t WIDTH = 640;
		static constexpr uint32_t HEIGHT = 360;
		static constexpr Pixel BACKGROUND{ 0, 0, 0, 255 };

		void SetUp() override
		{
			std::filesystem::current_path(SDL_GetBasePath());
			ASSERT_TRUE(mWindow.Initialize("GraphicsSystemTest", WIDTH, HEIGHT));
			mHasGraphics = GraphicsSystem::StaticInitialize(mWindow, false);
			if (!mHasGraphics)
			{
				// CI sets this variable where there must be a device, so that the test cannot be skipped there
				ASSERT_EQ(std::getenv("OMEGA_REQUIRE_GPU"), nullptr) << SDL_GetError();
				GTEST_SKIP() << "No GPU device: " << SDL_GetError();
			}
			GraphicsSystem::Get()->get().SetClearColor(Colors::Black);

			ASSERT_TRUE(mColorVertexShader.Initialize("../../Assets/Shaders/DoTransform.fx", VertexPC::Format));
			ASSERT_TRUE(mColorPixelShader.Initialize("../../Assets/Shaders/DoTransform.fx"));
			ASSERT_TRUE(mTextureVertexShader.Initialize("../../Assets/Shaders/DoTexturing.fx", VertexPX::Format));
			ASSERT_TRUE(mTexturePixelShader.Initialize("../../Assets/Shaders/DoTexturing.fx"));
			mTransformBuffer.Initialize();
			mTransformBuffer.Update(Matrix4::Identity);
			mCamera.SetNearPlane(0.1f);
			mCamera.SetFarPlane(100.0f);
		}

		void TearDown() override
		{
			if (mHasGraphics)
			{
				for (MeshBuffer* mesh : mMeshes)
				{
					mesh->Terminate();
				}
				mTransformBuffer.Terminate();
				mTexturePixelShader.Terminate();
				mTextureVertexShader.Terminate();
				mColorPixelShader.Terminate();
				mColorVertexShader.Terminate();
				GraphicsSystem::StaticTerminate();
			}
			mWindow.Terminate();
		}

		template<class DrawFunction>
		void DrawFrame(DrawFunction draw)
		{
			mWindow.ProcessMessage();
			auto& graphics = GraphicsSystem::Get()->get();
			graphics.BeginRender(mFps);
			mTransformBuffer.BindVS();
			mColorVertexShader.Bind();
			mColorPixelShader.Bind();
			draw();
			graphics.EndRender(mFps);

			const std::vector<uint32_t> pixels = graphics.ReadBackBuffer();
			ASSERT_EQ(pixels.size(), size_t{ WIDTH } * HEIGHT);
			mPixels.resize(pixels.size());
			std::memcpy(mPixels.data(), pixels.data(), pixels.size() * sizeof(uint32_t));
		}

		// x and y go from -1 to 1, with y up
		const Pixel& GetPixel(float x, float y) const
		{
			const auto pixelX = static_cast<uint32_t>((0.5f + 0.5f * x) * static_cast<float>(WIDTH));
			const auto pixelY = static_cast<uint32_t>((0.5f - 0.5f * y) * static_cast<float>(HEIGHT));
			return mPixels[pixelY * WIDTH + pixelX];
		}

		// Where the default camera shows a point: 60 degrees of vertical field of view, looking at +Z
		const Pixel& GetScenePixel(float x, float y, float z) const
		{
			const float scale = 1.7320508f / z;
			return GetPixel(x * scale * static_cast<float>(HEIGHT) / static_cast<float>(WIDTH), y * scale);
		}

		static void ExpectColor(const Pixel& actual, const Pixel& expected, int tolerance)
		{
			for (size_t i = 0; i < 4; ++i)
			{
				EXPECT_NEAR(actual[i], expected[i], tolerance) << "channel " << i;
			}
		}

		// A rectangle in the coordinates of the screen, with the front to the camera
		static std::array<VertexPC, 6> CreateRect(float left, float right, float z, const Color& color)
		{
			const VertexPC topLeft{ { left, 0.5f, z }, color };
			const VertexPC topRight{ { right, 0.5f, z }, color };
			const VertexPC bottomRight{ { right, -0.5f, z }, color };
			const VertexPC bottomLeft{ { left, -0.5f, z }, color };
			return { topLeft, topRight, bottomRight, topLeft, bottomRight, bottomLeft };
		}

		void InitializeRect(MeshBuffer& mesh, float left, float right, float z, const Color& color, bool dynamic = false)
		{
			const auto vertices = CreateRect(left, right, z, color);
			mesh.Initialize(vertices.data(), static_cast<uint32_t>(vertices.size()), dynamic);
			mMeshes.push_back(&mesh);
		}

		// The textured cube of MeshBuilder, at z = 6
		void DrawCube(float angle)
		{
			if (mMeshes.empty())
			{
				mFirst.Initialize(MeshBuilder::CreateCubePX());
				mMeshes.push_back(&mFirst);
			}
			Texture texture("../../Assets/Images/Sprites/flower.png");
			ASSERT_TRUE(texture.IsValid());
			Sampler sampler;
			sampler.Initialize(Sampler::Filter::Point, Sampler::AddressMode::Clamp);
			ASSERT_NO_FATAL_FAILURE(DrawFrame([&]
			{
				mTextureVertexShader.Bind();
				mTexturePixelShader.Bind();
				texture.BindPS();
				sampler.BindPS();
				Matrix4 world = Matrix4::RotationY(angle) * Matrix4::RotationX(-0.5f * angle) * Matrix4::Translation({ 0.0f, 0.0f, 6.0f });
				mTransformBuffer.Update(Transpose(world * mCamera.GetViewMatrix() * mCamera.GetPerspectiveMatrix()));
				mFirst.Draw();
			}));
			sampler.Terminate();
		}

		Core::Window mWindow;
		Core::FpsHelper mFps;
		bool mHasGraphics = false;
		Camera mCamera;
		VertexShader mColorVertexShader;
		PixelShader mColorPixelShader;
		VertexShader mTextureVertexShader;
		PixelShader mTexturePixelShader;
		TypedConstantBuffer<Matrix4> mTransformBuffer;
		MeshBuffer mFirst;
		MeshBuffer mSecond;
		std::vector<MeshBuffer*> mMeshes; // the ones to terminate
		std::vector<Pixel> mPixels;
	};

	TEST_F(GraphicsSystemTest, ClearsWithoutDraws)
	{
		GraphicsSystem::Get()->get().SetClearColor({ 1.0f, 0.0f, 0.2f, 1.0f });
		ASSERT_NO_FATAL_FAILURE(DrawFrame([] {}));
		ExpectColor(mPixels.front(), { 255, 0, 51, 255 }, 1);
		ExpectColor(mPixels.back(), { 255, 0, 51, 255 }, 1);
	}

	TEST_F(GraphicsSystemTest, BlendsTheColorsOfTheVertices)
	{
		const VertexPC triangle[] =
		{
			{ { 0.0f, 1.0f, 0.0f }, Colors::Red },
			{ { 1.0f, -1.0f, 0.0f }, Colors::Lime },
			{ { -1.0f, -1.0f, 0.0f }, Colors::Blue }
		};
		mFirst.Initialize(triangle, 3u);
		mMeshes.push_back(&mFirst);
		ASSERT_NO_FATAL_FAILURE(DrawFrame([this] { mFirst.Draw(); }));

		ExpectColor(GetPixel(-0.9f, 0.9f), BACKGROUND, 0);
		ExpectColor(GetPixel(0.0f, 0.9f), { 242, 6, 6, 255 }, 3);
		ExpectColor(GetPixel(0.9f, -0.9f), { 13, 236, 6, 255 }, 3);
		ExpectColor(GetPixel(-0.9f, -0.9f), { 13, 6, 236, 255 }, 3);
	}

	TEST_F(GraphicsSystemTest, CubeShowsTheImageUpright)
	{
		ASSERT_NO_FATAL_FAILURE(DrawCube(0.0f));
		SDL_Surface* image = SDL_LoadPNG("../../Assets/Images/Sprites/flower.png");
		ASSERT_NE(image, nullptr) << SDL_GetError();

		// Without rotation, the front face is at z = 5 and covers x and y from -1 to 1
		for (int row = 0; row < image->h; ++row)
		{
			for (int column = 0; column < image->w; ++column)
			{
				Pixel expected{};
				ASSERT_TRUE(SDL_ReadSurfacePixel(image, column, row, &expected[0], &expected[1], &expected[2], &expected[3]));
				const float u = (static_cast<float>(column) + 0.5f) / static_cast<float>(image->w);
				const float v = (static_cast<float>(row) + 0.5f) / static_cast<float>(image->h);
				SCOPED_TRACE(testing::Message() << "column " << column << ", row " << row);
				ExpectColor(GetScenePixel(2.0f * u - 1.0f, 1.0f - 2.0f * v, 5.0f), expected, 1);
			}
		}
		SDL_DestroySurface(image);
	}

	TEST_F(GraphicsSystemTest, CubeHasNoHoles)
	{
		// These angles turn the top and the bottom of the cube to the camera
		for (const float angle : { 3.1415927f, -3.1415927f })
		{
			ASSERT_NO_FATAL_FAILURE(DrawCube(angle));
			for (float y = -0.95f; y < 1.0f; y += 0.1f)
			{
				for (float x = -0.95f; x < 1.0f; x += 0.1f)
				{
					ASSERT_NE(GetScenePixel(x, y, 5.0f), BACKGROUND) << "angle " << angle << " at " << x << ", " << y;
				}
			}
		}
	}

	TEST_F(GraphicsSystemTest, NearerObjectHidesTheOther)
	{
		InitializeRect(mFirst, -0.5f, 0.5f, 0.2f, Colors::Red);
		InitializeRect(mSecond, 0.0f, 1.0f, 0.8f, Colors::Blue);
		ASSERT_NO_FATAL_FAILURE(DrawFrame([this]
		{
			mFirst.Draw();
			mSecond.Draw();
		}));
		ExpectColor(GetPixel(0.25f, 0.0f), { 255, 0, 0, 255 }, 0);
		ExpectColor(GetPixel(0.75f, 0.0f), { 0, 0, 255, 255 }, 0);
	}

	TEST_F(GraphicsSystemTest, EachDrawKeepsItsConstants)
	{
		InitializeRect(mFirst, -0.25f, 0.25f, 0.5f, Colors::Red);
		ASSERT_NO_FATAL_FAILURE(DrawFrame([this]
		{
			mTransformBuffer.Update(Transpose(Matrix4::Translation({ -0.5f, 0.0f, 0.0f })));
			mFirst.Draw();
			mTransformBuffer.Update(Transpose(Matrix4::Translation({ 0.5f, 0.0f, 0.0f })));
			mFirst.Draw();
		}));
		ExpectColor(GetPixel(-0.5f, 0.0f), { 255, 0, 0, 255 }, 0);
		ExpectColor(GetPixel(0.0f, 0.0f), BACKGROUND, 0);
		ExpectColor(GetPixel(0.5f, 0.0f), { 255, 0, 0, 255 }, 0);
	}

	TEST_F(GraphicsSystemTest, EachDrawKeepsItsVertices)
	{
		InitializeRect(mFirst, -1.0f, 1.0f, 0.5f, Colors::White, true);
		const auto left = CreateRect(-0.75f, -0.25f, 0.5f, Colors::Red);
		const auto right = CreateRect(0.25f, 0.75f, 0.5f, Colors::Blue);
		// Several frames, because the buffers of the first ones are used again
		for (int frame = 0; frame < 5; ++frame)
		{
			ASSERT_NO_FATAL_FAILURE(DrawFrame([&]
			{
				mFirst.Update(left.data(), 6);
				mFirst.Draw();
				mFirst.Update(right.data(), 6);
				mFirst.Draw();
			}));
			ExpectColor(GetPixel(-0.5f, 0.0f), { 255, 0, 0, 255 }, 0);
			ExpectColor(GetPixel(0.0f, 0.0f), BACKGROUND, 0);
			ExpectColor(GetPixel(0.5f, 0.0f), { 0, 0, 255, 255 }, 0);
		}
	}

	TEST_F(GraphicsSystemTest, BlendStates)
	{
		InitializeRect(mFirst, -1.0f, 1.0f, 0.8f, { 0.0f, 0.0f, 1.0f, 1.0f });
		InitializeRect(mSecond, -0.5f, 0.5f, 0.2f, { 0.5f, 0.0f, 0.5f, 0.4f });

		const std::pair<BlendState::Mode, Pixel> cases[] =
		{
			{ BlendState::Mode::Opaque, { 128, 0, 128, 102 } },
			{ BlendState::Mode::AlphaBlending, { 51, 0, 204, 194 } },
			{ BlendState::Mode::AlphaPremultipled, { 128, 0, 255, 255 } },
			{ BlendState::Mode::Additive, { 51, 0, 255, 255 } }
		};
		for (const auto& [mode, expected] : cases)
		{
			BlendState state;
			state.Initialize(mode);
			ASSERT_NO_FATAL_FAILURE(DrawFrame([&]
			{
				mFirst.Draw();
				state.Bind();
				mSecond.Draw();
				BlendState::ClearState();
			}));
			SCOPED_TRACE(static_cast<int>(mode));
			ExpectColor(GetPixel(0.0f, 0.0f), expected, 1);
			state.Terminate();
		}
	}

	TEST_F(GraphicsSystemTest, RasterizerStates)
	{
		// The second one is turned around: its left and right are swapped
		InitializeRect(mFirst, -0.75f, -0.25f, 0.5f, Colors::Red);
		InitializeRect(mSecond, 0.75f, 0.25f, 0.5f, Colors::Red);

		const auto draw = [this](RasterizerState::CullMode cullMode, RasterizerState::FillMode fillMode)
		{
			DrawFrame([&]
			{
				RasterizerState state;
				state.Initialize(cullMode, fillMode);
				state.Set();
				mFirst.Draw();
				mSecond.Draw();
				state.Clear();
				state.Terminate();
			});
		};
		const Pixel red{ 255, 0, 0, 255 };

		ASSERT_NO_FATAL_FAILURE(draw(RasterizerState::CullMode::Back, RasterizerState::FillMode::Solid));
		EXPECT_EQ(GetPixel(-0.4f, 0.0f), red);
		EXPECT_EQ(GetPixel(0.4f, 0.0f), BACKGROUND);

		ASSERT_NO_FATAL_FAILURE(draw(RasterizerState::CullMode::Front, RasterizerState::FillMode::Solid));
		EXPECT_EQ(GetPixel(-0.4f, 0.0f), BACKGROUND);
		EXPECT_EQ(GetPixel(0.4f, 0.0f), red);

		ASSERT_NO_FATAL_FAILURE(draw(RasterizerState::CullMode::None, RasterizerState::FillMode::Solid));
		EXPECT_EQ(GetPixel(-0.4f, 0.0f), red);
		EXPECT_EQ(GetPixel(0.4f, 0.0f), red);

		// Only the edges
		ASSERT_NO_FATAL_FAILURE(draw(RasterizerState::CullMode::None, RasterizerState::FillMode::Wireframe));
		EXPECT_EQ(GetPixel(-0.4f, 0.0f), BACKGROUND);
		const auto count = std::count(mPixels.begin(), mPixels.end(), red);
		EXPECT_GT(count, 500);
		EXPECT_LT(count, 5000);
	}

	TEST_F(GraphicsSystemTest, DrawsLines)
	{
		const VertexPC line[] = { { { -0.5f, 0.0f, 0.5f }, Colors::Red }, { { 0.5f, 0.0f, 0.5f }, Colors::Red } };
		mFirst.Initialize(line, 2u);
		mFirst.SetTopology(MeshBuffer::Topology::Lines);
		mMeshes.push_back(&mFirst);
		ASSERT_NO_FATAL_FAILURE(DrawFrame([this] { mFirst.Draw(); }));
		EXPECT_NEAR(static_cast<double>(std::count(mPixels.begin(), mPixels.end(), Pixel{ 255, 0, 0, 255 })), WIDTH / 2.0, 2.0);
	}

	TEST_F(GraphicsSystemTest, EmptySlotsAreBlack)
	{
		mFirst.Initialize(MeshBuilder::CreateCubePX());
		mMeshes.push_back(&mFirst);
		GraphicsSystem::Get()->get().SetClearColor(Colors::White);
		ASSERT_NO_FATAL_FAILURE(DrawFrame([this]
		{
			{
				// A texture that no longer exists leaves the slot empty
				Texture texture("../../Assets/Images/Sprites/flower.png");
				texture.BindPS();
			}
			mTextureVertexShader.Bind();
			mTexturePixelShader.Bind();
			mTransformBuffer.Update(Transpose(Matrix4::Translation({ 0.0f, 0.0f, 6.0f }) * mCamera.GetPerspectiveMatrix()));
			mFirst.Draw();
		}));
		ExpectColor(GetPixel(0.0f, 0.0f), { 0, 0, 0, 0 }, 0);
	}

	TEST_F(GraphicsSystemTest, ReadsPngAndJpg)
	{
		const Texture png("../../Assets/Images/Sprites/flower.png");
		EXPECT_TRUE(png.IsValid());
		EXPECT_EQ(png.GetWidth(), 32u);
		EXPECT_EQ(png.GetHeight(), 32u);

		// A JPG with the wrong extension
		const Texture jpg("../../Assets/Textures/Brazil_flag.png");
		EXPECT_TRUE(jpg.IsValid());
		EXPECT_GT(jpg.GetWidth(), 0u);
	}

	TEST_F(GraphicsSystemTest, ReportsMissingFiles)
	{
		const Texture texture("../../Assets/Images/missing.png");
		EXPECT_FALSE(texture.IsValid());
		EXPECT_EQ(texture.GetWidth(), 0u);
		texture.BindPS();

		VertexShader vertexShader;
		EXPECT_FALSE(vertexShader.Initialize("../../Assets/Shaders/Missing.fx", VertexPC::Format));
		PixelShader pixelShader;
		EXPECT_FALSE(pixelShader.Initialize("../../Assets/Shaders/DoTexturing.fx", "PSMissing"));
	}

	TEST_F(GraphicsSystemTest, TextureManagerLoadsEachFileOnce)
	{
		TextureManager manager("../../Assets/Images");
		const TextureId flower = manager.Load("Sprites/flower.png");
		const Texture* texture = manager.GetTexture(flower);
		ASSERT_NE(texture, nullptr);
		EXPECT_EQ(manager.Load("Sprites/flower.png"), flower);
		EXPECT_EQ(manager.GetTexture(flower), texture);
		EXPECT_NE(manager.Load("Sprites/tree0.png"), flower);
		manager.Clear();
		EXPECT_EQ(manager.GetTexture(flower), nullptr);
	}

	TEST_F(GraphicsSystemTest, BackBufferFollowsTheWindow)
	{
		ASSERT_NO_FATAL_FAILURE(DrawFrame([] {}));
		ASSERT_TRUE(SDL_SetWindowSize(mWindow.GetWindow(), 320, 200)) << SDL_GetError();
		SDL_SyncWindow(mWindow.GetWindow());
		mWindow.ProcessMessage();

		int width = 0;
		int height = 0;
		SDL_GetWindowSizeInPixels(mWindow.GetWindow(), &width, &height);
		ASSERT_NE(width, static_cast<int>(WIDTH));

		auto& graphics = GraphicsSystem::Get()->get();
		graphics.BeginRender(mFps);
		graphics.EndRender(mFps);
		EXPECT_EQ(graphics.GetBackBufferWidth(), static_cast<uint32_t>(width));
		EXPECT_EQ(graphics.GetBackBufferHeight(), static_cast<uint32_t>(height));
		EXPECT_EQ(graphics.ReadBackBuffer().size(), static_cast<size_t>(width) * static_cast<size_t>(height));
	}

	TEST_F(GraphicsSystemTest, RenderTargetBecomesATexture)
	{
		// The whole screen, with the image upright
		const VertexPX quad[] =
		{
			{ { -1.0f, 1.0f, 0.5f }, 0.0f, 0.0f }, { { 1.0f, 1.0f, 0.5f }, 1.0f, 0.0f }, { { 1.0f, -1.0f, 0.5f }, 1.0f, 1.0f },
			{ { -1.0f, 1.0f, 0.5f }, 0.0f, 0.0f }, { { 1.0f, -1.0f, 0.5f }, 1.0f, 1.0f }, { { -1.0f, -1.0f, 0.5f }, 0.0f, 1.0f }
		};
		mFirst.Initialize(quad, 6u);
		mMeshes.push_back(&mFirst);
		// Nearer than the quad, so it only works if each target has its own depth
		InitializeRect(mSecond, -0.75f, -0.25f, 0.1f, Colors::Red);
		VertexShader vertexShader;
		PixelShader pixelShader;
		ASSERT_TRUE(vertexShader.Initialize("PostProcessing.fx", VertexPX::Format));
		ASSERT_TRUE(pixelShader.Initialize("PostProcessing.fx", "PSNoProcessing"));

		for (const auto format : { RenderTarget::Format::RGBA_U8, RenderTarget::Format::RGBA_F16 })
		{
			RenderTarget target;
			ASSERT_TRUE(target.Initialize(200, 100, format));
			ASSERT_NO_FATAL_FAILURE(DrawFrame([&]
			{
				target.BeginRender();
				mTransformBuffer.Update(Transpose(Matrix4::Translation({ 0.0f, 0.5f, 0.0f })));
				mSecond.Draw();
				target.EndRender();

				vertexShader.Bind();
				pixelShader.Bind();
				target.BindPS(0);
				mFirst.Draw();
				target.UnBindPS(0);
			}));
			ExpectColor(GetPixel(-0.5f, 0.5f), { 255, 0, 0, 255 }, 1);
			ExpectColor(GetPixel(-0.5f, -0.5f), { 128, 128, 128, 255 }, 1);
			ExpectColor(GetPixel(0.5f, 0.5f), { 128, 128, 128, 255 }, 1);
			target.Terminate();
		}
		vertexShader.Terminate();
		pixelShader.Terminate();
	}

	TEST_F(GraphicsSystemTest, RenderTargetKeepsTheBackBuffer)
	{
		InitializeRect(mFirst, -0.75f, -0.25f, 0.5f, Colors::Red);
		InitializeRect(mSecond, 0.25f, 0.75f, 0.5f, Colors::Blue);
		RenderTarget target;
		ASSERT_TRUE(target.Initialize(200, 100, RenderTarget::Format::R_F16));
		ASSERT_NO_FATAL_FAILURE(DrawFrame([&]
		{
			mFirst.Draw();
			target.BeginRender();
			mFirst.Draw();
			target.EndRender();
			mSecond.Draw();
		}));
		target.Terminate();
		ExpectColor(GetPixel(-0.5f, 0.0f), { 255, 0, 0, 255 }, 0);
		ExpectColor(GetPixel(0.0f, 0.0f), BACKGROUND, 0);
		ExpectColor(GetPixel(0.5f, 0.0f), { 0, 0, 255, 255 }, 0);
	}

	TEST_F(GraphicsSystemTest, EveryRenderTargetFormatExists)
	{
		for (const auto format : { RenderTarget::Format::RGBA_U8, RenderTarget::Format::RGBA_F16, RenderTarget::Format::RGBA_U32,
			RenderTarget::Format::R_F16, RenderTarget::Format::R_S32 })
		{
			RenderTarget target;
			EXPECT_TRUE(target.Initialize(16, 16, format)) << static_cast<int>(format);
			target.Terminate();
		}
	}

	TEST_F(GraphicsSystemTest, SimpleDrawShowsLines)
	{
		SimpleDraw::StaticInitialize(4000);
		ASSERT_NO_FATAL_FAILURE(DrawFrame([this]
		{
			SimpleDraw::AddLine({ -1.0f, 0.5f, 5.0f }, { 1.0f, 0.5f, 5.0f }, Colors::Red);
			SimpleDraw::AddScreenLine(100.0f, 300.5f, 200.0f, 300.5f, Colors::Lime);
			SimpleDraw::Render(mCamera);
		}));
		EXPECT_EQ(std::count(mPixels.begin() + 300 * WIDTH, mPixels.begin() + 301 * WIDTH, Pixel{ 0, 255, 0, 255 }), 100);
		// The line can be on either side of the exact row
		const Pixel red{ 255, 0, 0, 255 };
		EXPECT_TRUE(GetScenePixel(0.0f, 0.5f, 5.0f) == red || GetScenePixel(0.0f, 0.5f + 0.02f, 5.0f) == red || GetScenePixel(0.0f, 0.5f - 0.02f, 5.0f) == red);

		// More than the buffer had, in one frame together with the 3D lines
		ASSERT_NO_FATAL_FAILURE(DrawFrame([this]
		{
			SimpleDraw::AddLine({ -1.0f, 0.5f, 5.0f }, { 1.0f, 0.5f, 5.0f }, Colors::Red);
			for (int row = 0; row < 350; ++row)
			{
				for (int i = 0; i < 5; ++i)
				{
					SimpleDraw::AddScreenLine(100.0f, static_cast<float>(row) + 0.5f, 200.0f, static_cast<float>(row) + 0.5f, Colors::Lime);
				}
			}
			SimpleDraw::Render(mCamera);
		}));
		EXPECT_EQ(std::count(mPixels.begin(), mPixels.end(), Pixel{ 0, 255, 0, 255 }), 350 * 100);
		EXPECT_GT(std::count(mPixels.begin(), mPixels.end(), red), 50);

		// Render empties the buffers
		ASSERT_NO_FATAL_FAILURE(DrawFrame([this] { SimpleDraw::Render(mCamera); }));
		EXPECT_EQ(std::count(mPixels.begin(), mPixels.end(), BACKGROUND), static_cast<int64_t>(mPixels.size()));
		SimpleDraw::StaticTerminate();
	}

	// Metal compiles the shaders here, and the pipelines check that the two stages match
	TEST_F(GraphicsSystemTest, EveryShaderDraws)
	{
		struct Case
		{
			const char* file;
			const char* vertexShader;
			uint32_t vertexFormat;
			const char* pixelShader;
		};
		const Case cases[] =
		{
			{ "DepthMap.fx", "VS", Vertex::Format, "PS" },
			{ "DoGouraudShading.fx", "VS", VertexPN::Format, "PS" },
			{ "DoNothing.fx", "VS", VE_Position, "PS" },
			{ "DoPhongShading.fx", "VS", VertexPN::Format, "PS" },
			{ "Earth.fx", "VSEarth", Vertex::Format, "PSEarth" },
			{ "Earth.fx", "VSCloud", Vertex::Format, "PSCloud" },
			{ "Ocean.fx", "VS", Vertex::Format, "PS" },
			{ "PostProcessing.fx", "VS", VertexPX::Format, "PSNoProcessing" },
			{ "PostProcessing.fx", "VS", VertexPX::Format, "PSSepiaTone" },
			{ "PostProcessing.fx", "VS", VertexPX::Format, "PSGreyScale" },
			{ "PostProcessing.fx", "VS", VertexPX::Format, "PSInverseColor" },
			{ "PostProcessing.fx", "VS", VertexPX::Format, "PSRadialBlur" },
			{ "SimpleDoNothing.fx", "VS", VertexPC::Format, "PS" },
			{ "SimpleDraw.fx", "VS", VertexPC::Format, "PS" },
			{ "Terrain.fx", "VS", Vertex::Format, "PS" }
		};

		int errors = 0;
		SDL_LogOutputFunction defaultOutput = nullptr;
		void* defaultData = nullptr;
		SDL_GetLogOutputFunction(&defaultOutput, &defaultData);
		SDL_SetLogOutputFunction([](void* userdata, int, SDL_LogPriority priority, const char* message)
		{
			if (priority >= SDL_LOG_PRIORITY_ERROR)
			{
				++*static_cast<int*>(userdata);
				std::printf("%s\n", message);
			}
		}, &errors);

		const Vertex vertices[3]{};
		mFirst.Initialize(vertices, 3u);
		mMeshes.push_back(&mFirst);
		for (const Case& item : cases)
		{
			SCOPED_TRACE(testing::Message() << item.file << " " << item.pixelShader);
			VertexShader vertexShader;
			PixelShader pixelShader;
			EXPECT_TRUE(vertexShader.Initialize(item.file, item.vertexShader, item.vertexFormat));
			EXPECT_TRUE(pixelShader.Initialize(item.file, item.pixelShader));
			DrawFrame([&]
			{
				vertexShader.Bind();
				pixelShader.Bind();
				mFirst.Draw();
			});
			vertexShader.Terminate();
			pixelShader.Terminate();
			EXPECT_EQ(errors, 0);
			errors = 0;
		}
		SDL_SetLogOutputFunction(defaultOutput, defaultData);
	}
}

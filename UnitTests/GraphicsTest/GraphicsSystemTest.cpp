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

		// The constant buffers of Standard.fx
		struct StandardTransform
		{
			Matrix4 world = Matrix4::Identity;
			Matrix4 wvp = Matrix4::Identity;
			Vector3 viewPosition = { 0.0f, 0.0f, -10.0f };
			float padding = 0.0f;
		};
		struct StandardSettings
		{
			float mapWeights[4]{};
			float brightness = 1.0f;
			int useShadow = 0;
			float depthBias = 0.0f;
			float padding = 0.0f;
		};
		struct StandardBones
		{
			Matrix4 transforms[256];
		};

		class StandardEffect
		{
		public:
			StandardEffect()
			{
				EXPECT_TRUE(mVertexShader.Initialize("../../Assets/Shaders/Standard.fx", BoneVertex::Format));
				EXPECT_TRUE(mPixelShader.Initialize("../../Assets/Shaders/Standard.fx"));
				transform.Initialize();
				bones.Initialize();
				mLight.Initialize();
				mMaterial.Initialize();
				mSettings.Initialize();
			}

			~StandardEffect()
			{
				mSettings.Terminate();
				mMaterial.Terminate();
				mLight.Terminate();
				bones.Terminate();
				transform.Terminate();
				mPixelShader.Terminate();
				mVertexShader.Terminate();
			}

			void Bind(const DirectionalLight& light, const Material& material)
			{
				mVertexShader.Bind();
				mPixelShader.Bind();
				transform.BindVS(0);
				mLight.Update(light);
				mLight.BindVS(1);
				mLight.BindPS(1);
				mMaterial.Update(material);
				mMaterial.BindPS(2);
				mSettings.Update({});
				mSettings.BindVS(3);
				mSettings.BindPS(3);
			}

			TypedConstantBuffer<StandardTransform> transform;
			TypedConstantBuffer<StandardBones> bones;

		private:
			VertexShader mVertexShader;
			PixelShader mPixelShader;
			TypedConstantBuffer<DirectionalLight> mLight;
			TypedConstantBuffer<Material> mMaterial;
			TypedConstantBuffer<StandardSettings> mSettings;
		};

		// A small square around a point of the screen, that follows only one bone. Without a texture,
		// the specular light gives its color.
		void InitializeBoneSquare(MeshBuffer& mesh, float x, float y, int bone, float weight)
		{
			std::vector<BoneVertex> vertices;
			for (const auto& corner : { Vector2{ -1.0f, 1.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 1.0f, -1.0f }, Vector2{ -1.0f, -1.0f } })
			{
				BoneVertex& vertex = vertices.emplace_back();
				vertex.position = { x + 0.1f * corner.x, y + 0.1f * corner.y, 0.5f };
				vertex.normal = { 0.0f, 0.0f, -1.0f };
				vertex.tangent = { 1.0f, 0.0f, 0.0f };
				vertex.boneIndices[2] = bone;
				vertex.boneWeights[2] = weight;
			}
			const uint32_t indices[] = { 0, 1, 2, 0, 2, 3 };
			mesh.Initialize(vertices.data(), 4u, indices, 6u);
			mMeshes.push_back(&mesh);
		}

		static constexpr DirectionalLight RED_SPECULAR{ { 0.0f, 0.0f, 1.0f }, 0.0f, Colors::Black, Colors::Black, Colors::Red };
		static constexpr Material WHITE_MATERIAL{ Colors::White, Colors::White, Colors::White, 1.0f };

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

		// A model that could not be loaded is empty, and the calls of a normal frame still work
		Model model;
		EXPECT_FALSE(model.Initialize("../../Assets/Models/Missing.model"));
		EXPECT_TRUE(model.meshData.empty());
		Animator animator;
		animator.Initialize(model);
		animator.Update(0.1f);
		model.Draw();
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

		struct Case
		{
			RenderTarget::Format format;
			bool onlyRed; // the other channels are read as 0
		};
		for (const auto& [format, onlyRed] : { Case{ RenderTarget::Format::RGBA_U8, false }, Case{ RenderTarget::Format::RGBA_F16, false },
			Case{ RenderTarget::Format::RGBA_U32, false }, Case{ RenderTarget::Format::R_F16, true }, Case{ RenderTarget::Format::R_S32, true } })
		{
			SCOPED_TRACE(static_cast<int>(format));
			const Pixel gray = onlyRed ? Pixel{ 128, 0, 0, 255 } : Pixel{ 128, 128, 128, 255 };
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
			ExpectColor(GetPixel(-0.5f, -0.5f), gray, 1);
			ExpectColor(GetPixel(0.5f, 0.5f), gray, 1);
			target.Terminate();
		}

		// With another color, and nothing drawn in the target
		RenderTarget target;
		ASSERT_TRUE(target.Initialize(200, 100, RenderTarget::Format::RGBA_U8));
		ASSERT_NO_FATAL_FAILURE(DrawFrame([&]
		{
			target.BeginRender(Colors::Blue);
			target.EndRender();

			vertexShader.Bind();
			pixelShader.Bind();
			target.BindPS(0);
			mFirst.Draw();
			target.UnBindPS(0);
		}));
		ExpectColor(GetPixel(0.0f, 0.0f), { 0, 0, 255, 255 }, 0);
		target.Terminate();

		vertexShader.Terminate();
		pixelShader.Terminate();
	}

	// The debug UI draws in the main window and in windows of its own with one pipeline
	TEST_F(GraphicsSystemTest, BackBufferHasTheFormatOfTheWindow)
	{
		SDL_GPUDevice* device = GraphicsSystem::Get()->get().GetDevice();
		EXPECT_EQ(SDL_GetGPUSwapchainTextureFormat(device, mWindow.GetWindow()), GraphicsSystem::BACK_BUFFER_FORMAT);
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

	TEST_F(GraphicsSystemTest, RenderTargetGoesBackToTheOneBefore)
	{
		// The whole screen, to see the first target
		const VertexPX quad[] =
		{
			{ { -1.0f, 1.0f, 0.5f }, 0.0f, 0.0f }, { { 1.0f, 1.0f, 0.5f }, 1.0f, 0.0f }, { { 1.0f, -1.0f, 0.5f }, 1.0f, 1.0f },
			{ { -1.0f, 1.0f, 0.5f }, 0.0f, 0.0f }, { { 1.0f, -1.0f, 0.5f }, 1.0f, 1.0f }, { { -1.0f, -1.0f, 0.5f }, 0.0f, 1.0f }
		};
		mFirst.Initialize(quad, 6u);
		mMeshes.push_back(&mFirst);
		// Behind the quad, so that it is hidden if it goes to the back buffer by mistake
		InitializeRect(mSecond, 0.25f, 0.75f, 0.9f, Colors::Blue);
		VertexShader vertexShader;
		PixelShader pixelShader;
		ASSERT_TRUE(vertexShader.Initialize("PostProcessing.fx", VertexPX::Format));
		ASSERT_TRUE(pixelShader.Initialize("PostProcessing.fx", "PSNoProcessing"));
		RenderTarget first;
		RenderTarget second;
		ASSERT_TRUE(first.Initialize(200, 100, RenderTarget::Format::RGBA_U8));
		ASSERT_TRUE(second.Initialize(50, 50, RenderTarget::Format::R_S32));
		ASSERT_NO_FATAL_FAILURE(DrawFrame([&]
		{
			first.BeginRender(Colors::Red);
			second.BeginRender();
			second.EndRender();
			mSecond.Draw(); // in the first target, which keeps its red
			first.EndRender();

			vertexShader.Bind();
			pixelShader.Bind();
			first.BindPS(0);
			mFirst.Draw();
			first.UnBindPS(0);
		}));
		first.Terminate();
		second.Terminate();
		vertexShader.Terminate();
		pixelShader.Terminate();
		ExpectColor(GetPixel(-0.5f, 0.0f), { 255, 0, 0, 255 }, 0);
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

		// The last of two lines in the same place is the visible one
		ASSERT_NO_FATAL_FAILURE(DrawFrame([this]
		{
			SimpleDraw::AddScreenLine(100.0f, 300.5f, 200.0f, 300.5f, Colors::Lime);
			SimpleDraw::AddScreenLine(100.0f, 300.5f, 200.0f, 300.5f, Colors::Red);
			SimpleDraw::Render(mCamera);
		}));
		EXPECT_EQ(std::count(mPixels.begin() + 300 * WIDTH, mPixels.begin() + 301 * WIDTH, Pixel{ 255, 0, 0, 255 }), 100);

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

	TEST_F(GraphicsSystemTest, SpritesFollowPivotFlipRotationAndSource)
	{
		SDL_Surface* image = SDL_LoadPNG("../../Assets/Images/Sprites/flower.png");
		ASSERT_NE(image, nullptr) << SDL_GetError();
		RendererManager::StaticInitialize();
		auto& renderer = RendererManager::Get()->get();
		const TextureId flower = renderer.LoadTexture("Sprites/flower.png");

		// The sprite has the size of the image, so each pixel has to match
		const auto expectImage = [&](int screenX, int screenY, auto getSource)
		{
			int different = 0;
			for (int y = 0; y < 32; ++y)
			{
				for (int x = 0; x < 32; ++x)
				{
					const auto [sourceX, sourceY] = getSource(x, y);
					Pixel expected{};
					SDL_ReadSurfacePixel(image, sourceX, sourceY, &expected[0], &expected[1], &expected[2], &expected[3]);
					const Pixel& actual = mPixels[static_cast<size_t>((screenY + y) * static_cast<int>(WIDTH) + screenX + x)];
					different += std::abs(actual[0] - expected[0]) > 2 || std::abs(actual[1] - expected[1]) > 2 || std::abs(actual[2] - expected[2]) > 2;
				}
			}
			EXPECT_EQ(different, 0);
		};
		using Source = std::pair<int, int>;

		ASSERT_NO_FATAL_FAILURE(DrawFrame([&]
		{
			renderer.DrawSprite(flower, { 100.0f, 50.0f }, 0.0f, Pivot::TopLeft);
			renderer.DrawSprite(flower, { 200.0f, 50.0f });
			renderer.DrawSprite(flower, { 300.0f, 50.0f }, 0.0f, Pivot::TopLeft, Flip::Horizontal);
			renderer.DrawSprite(flower, { 400.0f, 50.0f }, 0.0f, Pivot::BottomRight, Flip::Vertical);
			renderer.DrawSprite(flower, { 500.0f, 50.0f }, Constants::HalfPi);
			renderer.DrawSprite(SpriteRenderer::SpriteCommand(flower, { 100.0f, 200.0f }, 0.0f, Rect{ 8.0f, 4.0f, 24.0f, 12.0f }));
			renderer.Render();
		}));
		{ SCOPED_TRACE("top left"); expectImage(100, 50, [](int x, int y) { return Source{ x, y }; }); }
		{ SCOPED_TRACE("center"); expectImage(184, 34, [](int x, int y) { return Source{ x, y }; }); }
		{ SCOPED_TRACE("horizontal"); expectImage(300, 50, [](int x, int y) { return Source{ 31 - x, y }; }); }
		{ SCOPED_TRACE("vertical"); expectImage(368, 18, [](int x, int y) { return Source{ x, 31 - y }; }); }
		{ SCOPED_TRACE("rotated clockwise"); expectImage(484, 34, [](int x, int y) { return Source{ y, 31 - x }; }); }

		// The part of the image: 16x8 pixels around the position
		size_t covered = 0;
		for (size_t y = 180; y < 220; ++y)
		{
			for (size_t x = 80; x < 120; ++x)
			{
				covered += mPixels[y * WIDTH + x] != BACKGROUND;
			}
		}
		EXPECT_EQ(covered, 16u * 8u);

		// Render empties the list
		ASSERT_NO_FATAL_FAILURE(DrawFrame([&] { renderer.Render(); }));
		EXPECT_EQ(mPixels[60 * WIDTH + 110], BACKGROUND);
		RendererManager::StaticTerminate();
		SDL_DestroySurface(image);
	}

	TEST_F(GraphicsSystemTest, SpritesCoverTheSceneAndKeepItsState)
	{
		InitializeRect(mFirst, -1.0f, 0.0f, 0.0f, Colors::Red);
		RendererManager::StaticInitialize();
		auto& renderer = RendererManager::Get()->get();
		const TextureId flower = renderer.LoadTexture("Sprites/flower.png");
		RasterizerState noCulling;
		noCulling.Initialize(RasterizerState::CullMode::None, RasterizerState::FillMode::Solid);
		InitializeRect(mSecond, 1.0f, 0.5f, 0.5f, Colors::Blue); // turned around
		ASSERT_NO_FATAL_FAILURE(DrawFrame([&]
		{
			noCulling.Set();
			mFirst.Draw();
			renderer.DrawSprite(flower, { 160.0f, 180.0f });
			renderer.Render();
			mTransformBuffer.BindVS();
			mTransformBuffer.Update(Matrix4::Identity);
			mColorVertexShader.Bind();
			mColorPixelShader.Bind();
			mSecond.Draw();
			noCulling.Clear();
		}));
		EXPECT_NE(mPixels[165 * WIDTH + 145], (Pixel{ 255, 0, 0, 255 }));
		ExpectColor(GetPixel(-0.9f, 0.0f), { 255, 0, 0, 255 }, 0);
		ExpectColor(GetPixel(0.75f, 0.0f), { 0, 0, 255, 255 }, 0);
		RendererManager::StaticTerminate();
	}

	TEST_F(GraphicsSystemTest, TextHasTheRightPlaceSizeAndColor)
	{
		struct Bounds { size_t left = WIDTH, top = HEIGHT, right = 0, bottom = 0; };
		RendererManager::StaticInitialize();
		auto& renderer = RendererManager::Get()->get();
		const auto draw = [&](std::wstring_view text, float size) -> Bounds
		{
			DrawFrame([&]
			{
				renderer.DrawScreenText(text, { 100.0f, 60.0f }, size, Colors::Red);
				renderer.Render();
			});
			Bounds bounds;
			for (size_t i = 0; i < mPixels.size(); ++i)
			{
				if (mPixels[i][0] > 128)
				{
					EXPECT_EQ(mPixels[i][1], 0);
					bounds.left = std::min(bounds.left, i % WIDTH);
					bounds.right = std::max(bounds.right, i % WIDTH);
					bounds.top = std::min(bounds.top, i / WIDTH);
					bounds.bottom = std::max(bounds.bottom, i / WIDTH);
				}
			}
			return bounds;
		};

		// In this font, every character is as wide as 60% of its size, and capitals are 66% high
		const Bounds one = draw(L"H", 40.0f);
		EXPECT_GE(one.left, 100u);
		EXPECT_LE(one.right, 124u);
		EXPECT_GE(one.top, 60u);
		EXPECT_NEAR(static_cast<double>(one.bottom - one.top + 1), 26.0, 2.0);

		const Bounds three = draw(L"HHH", 40.0f);
		EXPECT_NEAR(static_cast<double>(three.right - one.right), 48.0, 1.0);

		const Bounds twoLines = draw(L"H\nH", 40.0f);
		EXPECT_EQ(twoLines.right, one.right);
		EXPECT_NEAR(static_cast<double>(twoLines.bottom - one.bottom), 45.0, 2.0);

		// The accent is above the letter, also when the bytes of UTF-8 come as separate characters
		const Bounds accent = draw(L"\u00C1", 40.0f);
		const std::vector<Pixel> pixels = mPixels;
		EXPECT_LT(accent.top, one.top);
		draw(L"\u00C3\u0081", 40.0f);
		EXPECT_EQ(mPixels, pixels);

		// What the font does not have
		draw(L"\u4E2D", 40.0f);
		const std::vector<Pixel> unknown = mPixels;
		draw(L"?", 40.0f);
		EXPECT_EQ(mPixels, unknown);
		RendererManager::StaticTerminate();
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
			{ "Sprite.fx", "VS", VE_Position | VE_Color | VE_TextCoord, "PS" },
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

	TEST_F(GraphicsSystemTest, BonesMoveTheVertices)
	{
		StandardEffect effect;
		// The last bone, to be sure that all of them reach the shader
		InitializeBoneSquare(mFirst, 0.5f, 0.0f, 255, 1.0f);
		auto bones = std::make_unique<StandardBones>();
		for (int frame = 0; frame < 3; ++frame)
		{
			ASSERT_NO_FATAL_FAILURE(DrawFrame([&]
			{
				effect.Bind(RED_SPECULAR, WHITE_MATERIAL);
				effect.transform.Update({});
				effect.bones.BindVS(5);
				// Each draw keeps its bones. The square goes to the top, and then to the left and a bit down.
				bones->transforms[255] = Transpose(Matrix4::RotationZ(Constants::HalfPi));
				effect.bones.Update(*bones);
				mFirst.Draw();
				bones->transforms[255] = Transpose(Matrix4::Translation({ -1.0f, -0.25f, 0.0f }));
				effect.bones.Update(*bones);
				mFirst.Draw();
			}));
			ExpectColor(GetPixel(0.0f, 0.5f), { 255, 0, 0, 255 }, 2);
			ExpectColor(GetPixel(-0.5f, -0.25f), { 255, 0, 0, 255 }, 2);
			ExpectColor(GetPixel(0.5f, 0.0f), BACKGROUND, 0);
			ExpectColor(GetPixel(0.0f, -0.5f), BACKGROUND, 0);
		}
	}

	TEST_F(GraphicsSystemTest, VerticesWithoutBonesStay)
	{
		StandardEffect effect;
		InitializeBoneSquare(mFirst, 0.5f, 0.0f, 0, 0.0f);
		// Nothing in the slot of the bones, as in the examples without a skeleton
		ASSERT_NO_FATAL_FAILURE(DrawFrame([&]
		{
			effect.Bind(RED_SPECULAR, WHITE_MATERIAL);
			effect.transform.Update({});
			mFirst.Draw();
		}));
		ExpectColor(GetPixel(0.5f, 0.0f), { 255, 0, 0, 255 }, 2);
		ExpectColor(GetPixel(-0.5f, 0.0f), BACKGROUND, 0);
	}

	TEST_F(GraphicsSystemTest, LocalLightsReachOnlyTheirRange)
	{
		StandardEffect effect;
		InitializeBoneSquare(mFirst, -0.5f, 0.0f, 0, 0.0f);
		InitializeBoneSquare(mSecond, 0.5f, 0.0f, 0, 0.0f);
		TypedConstantBuffer<LocalLights> buffer;
		buffer.Initialize();
		constexpr DirectionalLight NO_LIGHT{ { 0.0f, 0.0f, 1.0f }, 0.0f, Colors::Black, Colors::Black, Colors::Black };
		const auto draw = [&](const LocalLights& lights)
		{
			DrawFrame([&]
			{
				effect.Bind(NO_LIGHT, WHITE_MATERIAL);
				effect.transform.Update({});
				buffer.Update(lights);
				buffer.BindPS(6);
				mFirst.Draw();
				mSecond.Draw();
			});
		};
		const Pixel dark = BACKGROUND;

		// One unit in front of each square, which is half of the range: (1 - 0.5 * 0.5) squared is 0.5625
		LocalLights lights;
		ASSERT_TRUE(lights.Add(PointLight{ { -0.5f, 0.0f, -0.5f }, 2.0f, Colors::Black, Colors::Red }));
		ASSERT_NO_FATAL_FAILURE(draw(lights));
		ExpectColor(GetPixel(-0.5f, 0.0f), { 143, 0, 0, 255 }, 3);

		// Too far from both
		lights.pointLights[0].range = 0.9f;
		ASSERT_NO_FATAL_FAILURE(draw(lights));
		ExpectColor(GetPixel(-0.5f, 0.0f), dark, 0);
		ExpectColor(GetPixel(0.5f, 0.0f), dark, 0);

		// Behind the squares
		lights.pointLights[0].range = 2.0f;
		lights.pointLights[0].position.z = 1.5f;
		ASSERT_NO_FATAL_FAILURE(draw(lights));
		ExpectColor(GetPixel(-0.5f, 0.0f), dark, 0);

		// The cone reaches only the right square, and the last place works too
		lights.Clear();
		SpotLight spot;
		spot.position = { 0.5f, 0.0f, -0.5f };
		spot.range = 2.0f;
		spot.direction = { 0.0f, 0.0f, 3.0f }; // any length
		spot.diffuse = Colors::Black;
		spot.specular = Colors::Black;
		while (lights.Add(spot)) {}
		ASSERT_EQ(lights.spotLightCount, LocalLights::MAX_COUNT);
		lights.spotLights[LocalLights::MAX_COUNT - 1].specular = Colors::Lime;
		ASSERT_NO_FATAL_FAILURE(draw(lights));
		ExpectColor(GetPixel(0.5f, 0.0f), { 0, 143, 0, 255 }, 3);
		ExpectColor(GetPixel(-0.5f, 0.0f), dark, 0);

		// Turned away
		lights.spotLights[LocalLights::MAX_COUNT - 1].direction = { 0.0f, 0.0f, -1.0f };
		ASSERT_NO_FATAL_FAILURE(draw(lights));
		ExpectColor(GetPixel(0.5f, 0.0f), dark, 0);
		buffer.Terminate();
	}

	TEST_F(GraphicsSystemTest, CameraKnowsWhichModelsItSees)
	{
		Model model;
		ASSERT_TRUE(model.Initialize("../../Assets/Models/Capoeira/Capoeira.model"));
		Animator animator;
		animator.Initialize(model);
		animator.Update(0.5f);
		mCamera.SetPosition({ 0.0f, 100.0f, -350.0f });
		mCamera.SetFarPlane(1000.0f);
		const auto isVisible = [&](const Vector3& position)
		{
			return model.IsVisible(mCamera.GetFrustum(), Matrix4::Translation(position), animator.GetBoneMatrices());
		};
		EXPECT_TRUE(isVisible(Vector3::Zero));
		EXPECT_TRUE(isVisible({ 340.0f, 0.0f, 0.0f })); // cut by the right side, which is at about 359
		EXPECT_FALSE(isVisible({ 700.0f, 0.0f, 0.0f }));
		EXPECT_FALSE(isVisible({ 0.0f, 0.0f, -700.0f })); // behind the camera
		EXPECT_FALSE(isVisible({ 0.0f, 0.0f, 1000.0f })); // after the far plane
		mCamera.SetDirection({ 0.0f, 0.0f, -1.0f });
		EXPECT_FALSE(isVisible(Vector3::Zero));
		EXPECT_TRUE(isVisible({ 0.0f, 0.0f, -700.0f }));
		model.Terminate();
	}

	TEST_F(GraphicsSystemTest, ModelFollowsItsAnimation)
	{
		StandardEffect effect;
		Model model;
		ASSERT_TRUE(model.Initialize("../../Assets/Models/Capoeira/Capoeira.model"));
		ASSERT_FALSE(model.meshBuffers.empty());
		ASSERT_FALSE(model.animationSet.clips.empty());
		Animator animator;
		animator.Initialize(model);
		animator.PlayAnimation(0);
		mCamera.SetPosition({ 0.0f, 100.0f, -350.0f });
		mCamera.SetFarPlane(1000.0f);

		const auto drawModel = [&]
		{
			auto bones = std::make_unique<StandardBones>();
			std::ranges::copy(animator.GetBoneMatrices(), bones->transforms);
			DrawFrame([&]
			{
				const DirectionalLight light{ { 0.0f, 0.0f, 1.0f }, 0.0f, Colors::White, Colors::Black, Colors::Black };
				effect.Bind(light, WHITE_MATERIAL);
				StandardTransform transform;
				transform.viewPosition = mCamera.GetPosition();
				transform.wvp = Transpose(mCamera.GetViewMatrix() * mCamera.GetPerspectiveMatrix());
				effect.transform.Update(transform);
				effect.bones.Update(*bones);
				effect.bones.BindVS(5);
				model.Draw();
			});
			return static_cast<size_t>(std::ranges::count_if(mPixels, [](const Pixel& pixel) { return pixel != BACKGROUND; }));
		};

		animator.Update(0.0f);
		const size_t firstCount = drawModel();
		const std::vector<Pixel> firstPixels = mPixels;
		animator.Update(0.5f);
		const size_t secondCount = drawModel();

		// It fills part of the screen, and the pose changes
		EXPECT_GT(firstCount, mPixels.size() / 100);
		EXPECT_LT(firstCount, mPixels.size() / 2);
		EXPECT_GT(secondCount, mPixels.size() / 100);
		EXPECT_LT(secondCount, mPixels.size() / 2);
		EXPECT_TRUE(firstPixels != mPixels);
		animator.Terminate();
		model.Terminate();
	}
}

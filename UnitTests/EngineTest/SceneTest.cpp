#include <OmegaEngine/Inc/Omega.h>
#include <gtest/gtest.h>

#include <cstdlib>
#include <functional>

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

namespace EngineTest
{
	struct Scene
	{
		std::function<void()> initialize;
		std::function<void()> render;
		std::function<void()> terminate;
		std::function<void()> debugUI = [] {};
	};

	// Draws with the whole App, and leaves the pixels of the second frame in sPixels.
	// The lines that DebugUI adds are only there from the second frame on.
	class SceneState : public AppState
	{
	public:
		void Initialize() override { sScene.initialize(); }
		void Terminate() override { sScene.terminate(); }
		void Update([[maybe_unused]] float deltaTime) override
		{
			if (sFrames++ > 1)
			{
				sPixels = GraphicsSystem::Get()->get().ReadBackBuffer();
				MainApp().Quit();
			}
		}
		void Render() override { sScene.render(); }
		void DebugUI() override { sScene.debugUI(); }

		static inline Scene sScene;
		static inline std::vector<uint32_t> sPixels;
		static inline int sFrames = 0;
	};

	class SceneTest : public ::testing::Test
	{
	protected:
		static constexpr uint32_t WIDTH = 320;
		static constexpr uint32_t HEIGHT = 240;
		static constexpr uint32_t BLACK = 0xff000000u;

		void DrawScene(Scene scene)
		{
			SceneState::sScene = std::move(scene);
			SceneState::sPixels.clear();
			SceneState::sFrames = 0;
			MainApp().AddState<SceneState>("Scene");
			AppConfig config{ "SceneTest", WIDTH, HEIGHT };
			config.showFps = false;
			MainApp().Run(config);
			SceneState::sScene = {};
			if (SceneState::sFrames == 0 && std::getenv("OMEGA_REQUIRE_GPU") == nullptr)
			{
				GTEST_SKIP() << "No GPU device";
			}
			ASSERT_EQ(SceneState::sPixels.size(), size_t{ WIDTH } * HEIGHT);
		}

		// Part of the lines of the screen that is not black, from 0 to 1
		static double GetFilledPart(uint32_t firstLine, uint32_t lastLine)
		{
			const auto begin = SceneState::sPixels.begin();
			const auto filled = std::count_if(begin + firstLine * WIDTH, begin + lastLine * WIDTH, [](uint32_t pixel) { return pixel != BLACK; });
			return static_cast<double>(filled) / ((lastLine - firstLine) * WIDTH);
		}

		Camera mCamera;
	};

	TEST_F(SceneTest, TerrainFillsTheGround)
	{
		Terrain terrain;
		mCamera.SetPosition({ 100.0f, 40.0f, 0.0f });
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[&]
			{
				terrain.Initialize(200, 200, 1.0f);
				terrain.SetHeightScale(10.0f);
				terrain.LoadHeightmap("../../Assets/Heightmaps/heightmap_200x200.raw");
				terrain.LoadHeightmap("Missing.raw"); // keeps the last one
				terrain.SetDirectionalLight({ { 0.0f, -1.0f, 0.0f }, 0.0f, Colors::Gray, Colors::White, Colors::White });
			},
			[&] { terrain.Render(mCamera); },
			[&] { terrain.Terminate(); }
		}));
		if (IsSkipped()) return;
		EXPECT_EQ(GetFilledPart(0, HEIGHT / 2), 0.0); // the camera is above all of it
		EXPECT_GT(GetFilledPart(HEIGHT * 3 / 4, HEIGHT), 0.9);
	}

	TEST_F(SceneTest, SkydomeSurroundsTheCamera)
	{
		Skydome skydome;
		mCamera.SetPosition({ 5000.0f, 0.0f, 0.0f }); // the sky follows the camera
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[&]
			{
				skydome.Initialize("hdri_sky.jpg");
				skydome.SetSize(500.0f, 32, 32);
				skydome.Update(mCamera);
			},
			[&] { skydome.Render(mCamera); },
			[&] { skydome.Terminate(); }
		}));
		if (IsSkipped()) return;
		EXPECT_EQ(GetFilledPart(0, HEIGHT), 1.0);
	}

	TEST_F(SceneTest, ClothShowsItsTexture)
	{
		Cloth cloth;
		mCamera.SetPosition({ 0.0f, 0.0f, -20.0f });
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[&]
			{
				Cloth::Settings settings;
				settings.path = "../../Assets/Textures/Brazil_flag.png";
				settings.width = 10;
				settings.height = 10;
				cloth.Initialize(settings);
				cloth.SetShowCloth(true);
				cloth.SetShowTextureCloth(true);
			},
			[&]
			{
				cloth.Update(0.01f);
				cloth.Render(mCamera);
			},
			[&] { cloth.Terminate(); }
		}));
		if (IsSkipped()) return;
		EXPECT_GT(GetFilledPart(0, HEIGHT), 0.05);
		EXPECT_LT(GetFilledPart(0, HEIGHT), 0.5);
	}

	TEST_F(SceneTest, LinesFromDebugUIAreDrawn)
	{
		mCamera.SetPosition({ 0.0f, 0.0f, -5.0f });
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[] {},
			[&] { SimpleDraw::Render(mCamera); },
			[] {},
			[] { SimpleDraw::AddAABB({ Vector3::Zero, Vector3::One }, Colors::LightGreen); }
		}));
		if (IsSkipped()) return;
		EXPECT_GT(GetFilledPart(0, HEIGHT), 0.0);
	}

	TEST_F(SceneTest, ClothHangsFromItsStartPosition)
	{
		Cloth cloth;
		mCamera.SetPosition({ 0.0f, 0.0f, -20.0f });
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[&]
			{
				Cloth::Settings settings;
				settings.path = "../../Assets/Textures/Brazil_flag.png";
				settings.width = 10;
				settings.height = 5;
				settings.startPosition = { 0.0f, 3.0f, 0.0f };
				cloth.Initialize(settings);
				cloth.SetShowCloth(true);
				cloth.SetShowTextureCloth(true);
				for (int i = 0; i < 300; ++i)
				{
					cloth.Update(1.0f / 60.0f);
				}
			},
			[&] { cloth.Render(mCamera); },
			[&] { cloth.Terminate(); }
		}));
		if (IsSkipped()) return;
		// The first row stays at the height 5.5, above the center of the camera
		EXPECT_GT(GetFilledPart(0, HEIGHT / 2), 0.05);
		EXPECT_LT(GetFilledPart(HEIGHT / 2, HEIGHT), 0.05);
	}
}

#include <OmegaEngine/Inc/Omega.h>
#include <gtest/gtest.h>

#include <cstdlib>
#include <fstream>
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

	// A world with the services that a model needs, which sees 10 units from the center to each side
	class ModelSceneTest : public SceneTest
	{
	protected:
		void InitializeWorld()
		{
			if (mWorld.GetService<CameraService>() == nullptr)
			{
				mWorld.AddService<CameraService>();
				mWorld.AddService<RenderService>();
			}
			mWorld.Initialize(10);
			mWorld.GetService<CameraService>()->GetActiveCamera().SetPosition({ 0.0f, 0.0f, -17.0f });
		}

		// The model is about 180 units tall, with the origin between the feet
		GameObjectHandle CreateDancer(const Vector3& position, bool animated)
		{
			return mWorld.Create("Dancer", [&](GameObject& object)
			{
				if (animated)
				{
					object.AddComponent<AnimatorComponent>();
				}
				object.AddComponent<ModelComponent>()->fileName = "../../Assets/Models/Capoeira/Capoeira.model";
				auto* transform = object.AddComponent<TransformComponent>();
				transform->position = position;
				transform->scale = Vector3(0.05f);
			});
		}

		// How many pixels are not black in the left or in the right half of the screen
		static size_t CountPixels(bool right)
		{
			size_t count = 0;
			for (size_t i = 0; i < SceneState::sPixels.size(); ++i)
			{
				count += (i % WIDTH >= WIDTH / 2) == right && SceneState::sPixels[i] != BLACK;
			}
			return count;
		}

		GameWorld mWorld;
	};

	TEST_F(ModelSceneTest, ModelIsDrawnWhereTheObjectIs)
	{
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[&]
			{
				InitializeWorld();
				// The position comes from the parent
				const GameObjectHandle parent = mWorld.Create("Parent", [](GameObject& object)
				{
					object.AddComponent<TransformComponent>()->position = { 7.0f, 0.0f, 0.0f };
				});
				const GameObjectHandle dancer = CreateDancer({ 0.0f, -5.0f, 0.0f }, false);
				dancer->SetParent(parent);
				const GameObjectHandle other = CreateDancer({ -7.0f, -5.0f, 0.0f }, false);
				EXPECT_EQ(dancer->GetComponent<ModelComponent>()->GetModel(), other->GetComponent<ModelComponent>()->GetModel());
				mWorld.Destroy(other);
			},
			[&] { mWorld.Render(); },
			[&] { mWorld.Terminate(); }
		}));
		if (IsSkipped()) return;
		EXPECT_EQ(CountPixels(false), 0u);
		EXPECT_GT(CountPixels(true), 1000u);
	}

	TEST_F(ModelSceneTest, SkipsTheModelsOutsideOfTheView)
	{
		size_t drawn = 0;
		size_t drawnAfterMoving = 0;
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[&]
			{
				InitializeWorld();
				CreateDancer({ 7.0f, -5.0f, 0.0f }, true);
				CreateDancer({ 30.0f, -5.0f, 0.0f }, true); // too far to the right
				CreateDancer({ 0.0f, -5.0f, -40.0f }, false); // behind the camera
				auto& camera = mWorld.GetService<CameraService>()->GetActiveCamera();
				auto* renderService = mWorld.GetService<RenderService>();
				camera.SetPosition({ 30.0f, 0.0f, -17.0f });
				mWorld.Render();
				drawnAfterMoving = renderService->GetDrawnCount();
				camera.SetPosition({ 0.0f, 0.0f, -17.0f });
			},
			[&]
			{
				mWorld.Render();
				drawn = mWorld.GetService<RenderService>()->GetDrawnCount();
			},
			[&] { mWorld.Terminate(); }
		}));
		if (IsSkipped()) return;
		EXPECT_EQ(drawn, 1u);
		EXPECT_EQ(drawnAfterMoving, 1u);
		EXPECT_GT(CountPixels(true), 1000u);
	}

	TEST_F(ModelSceneTest, LocalLightsReachTheModels)
	{
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[&]
			{
				InitializeWorld();
				CreateDancer({ -6.0f, -5.0f, 0.0f }, false);
				CreateDancer({ 6.0f, -5.0f, 0.0f }, false);
				auto* renderService = mWorld.GetService<RenderService>();
				renderService->SetDirectionalLight({ Vector3::ZAxis, 0.0f, Colors::Black, Colors::Black, Colors::Black });
				PointLight light;
				light.position = { 6.0f, 0.0f, -5.0f };
				light.range = 9.0f; // the left dancer is at 13
				EXPECT_TRUE(renderService->GetLocalLights().Add(light));
			},
			[&] { mWorld.Render(); },
			[&] { mWorld.Terminate(); }
		}));
		if (IsSkipped()) return;
		EXPECT_EQ(CountPixels(false), 0u);
		EXPECT_GT(CountPixels(true), 1000u);
	}

	TEST_F(ModelSceneTest, AnimatorChangesThePose)
	{
		std::vector<uint32_t> pixels[3];
		for (int i = 0; i < 3; ++i)
		{
			ASSERT_NO_FATAL_FAILURE(DrawScene({
				[&]
				{
					InitializeWorld();
					const GameObjectHandle dancer = CreateDancer({ 0.0f, -5.0f, 0.0f }, i > 0);
					mWorld.Update(i == 2 ? 1.0f : 0.0f);
					if (auto* animator = dancer->GetComponent<AnimatorComponent>())
					{
						EXPECT_FALSE(animator->GetPose().empty());
						EXPECT_FALSE(animator->Play(100));
						EXPECT_FALSE(animator->Play(-1));
					}
				},
				[&] { mWorld.Render(); },
				[&] { mWorld.Terminate(); }
			}));
			if (IsSkipped()) return;
			pixels[i] = SceneState::sPixels;
			EXPECT_GT(CountPixels(false) + CountPixels(true), 1000u);
		}
		EXPECT_NE(pixels[0], pixels[1]); // the bind pose and the start of the animation
		EXPECT_NE(pixels[1], pixels[2]);
	}

	TEST_F(ModelSceneTest, AnimatorBlendsToAnAnimationOfAnotherFile)
	{
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[&]
			{
				InitializeWorld();
				const GameObjectHandle dancer = CreateDancer({ 0.0f, -5.0f, 0.0f }, true);
				auto* animator = dancer->GetComponent<AnimatorComponent>();
				EXPECT_FALSE(animator->Play(1));
				auto* renderService = mWorld.GetService<RenderService>();
				const auto& fileName = dancer->GetComponent<ModelComponent>()->fileName;
				EXPECT_FALSE(renderService->AddAnimations(fileName, "Missing.model"));
				ASSERT_TRUE(renderService->AddAnimations(fileName, "../../Assets/Models/Samba/SambaDancing.model"));

				// How far the bones are from the pose at the start of the first animation
				const std::vector<Matrix4> start(animator->GetPose().begin(), animator->GetPose().end());
				const auto getDistance = [&]
				{
					float distance = 0.0f;
					for (size_t i = 0; i < start.size(); ++i)
					{
						for (size_t j = 0; j < start[i].v.size(); ++j)
						{
							distance += std::abs(animator->GetPose()[i].v[j] - start[i].v[j]);
						}
					}
					return distance;
				};
				ASSERT_TRUE(animator->Play(1));
				const float full = getDistance();
				ASSERT_TRUE(animator->Play(0));
				EXPECT_FLOAT_EQ(getDistance(), 0.0f);
				ASSERT_TRUE(animator->Play(1, 0.5f));
				mWorld.Update(0.01f);
				EXPECT_LT(getDistance(), full * 0.1f);
				ASSERT_TRUE(animator->Play(1, 0.5f)); // does not start again
				mWorld.Update(0.5f);
				EXPECT_GT(getDistance(), full * 0.5f);
			},
			[&] { mWorld.Render(); },
			[&] { mWorld.Terminate(); }
		}));
	}

	TEST_F(ModelSceneTest, ReadsTheTemplateAndSurvivesAMissingModel)
	{
		const auto path = std::filesystem::temp_directory_path() / "OmegaModelSceneTest.json";
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[&]
			{
				InitializeWorld(); // the App registered the components
				std::ofstream(path) << R"({ "GameObject": { "Components": {
					"TransformComponent": {},
					"ModelComponent": { "FileName": "Missing.model" },
					"AnimatorComponent": { "Clip": 3, "Speed": 2.5 }
				} } })";
				const GameObjectHandle object = mWorld.Create(path, "Missing");
				std::filesystem::remove(path);
				ASSERT_TRUE(object.IsValid());
				EXPECT_EQ(object->GetComponent<ModelComponent>()->fileName, "Missing.model");
				EXPECT_EQ(object->GetComponent<AnimatorComponent>()->clip, 3);
				EXPECT_FLOAT_EQ(object->GetComponent<AnimatorComponent>()->speed, 2.5f);
				EXPECT_TRUE(object->GetComponent<AnimatorComponent>()->GetPose().empty());
				mWorld.Update(0.1f);
			},
			[&] { mWorld.Render(); },
			[&] { mWorld.Terminate(); }
		}));
		if (IsSkipped()) return;
		EXPECT_EQ(CountPixels(false) + CountPixels(true), 0u);
	}
}

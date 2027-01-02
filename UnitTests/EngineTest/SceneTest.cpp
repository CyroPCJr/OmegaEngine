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
		void InitializeWorld(uint32_t capacity = 10)
		{
			if (mWorld.GetService<CameraService>() == nullptr)
			{
				mWorld.AddService<CameraService>();
				mWorld.AddService<RenderService>();
			}
			mWorld.Initialize(capacity);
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

	TEST_F(ModelSceneTest, ModelWithoutTextureShowsItsMaterial)
	{
		// The ground, with the texture removed in the same way as ModelImporter writes it
		const auto folder = std::filesystem::temp_directory_path() / "OmegaModelWithoutTexture";
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[&]
			{
				std::filesystem::create_directories(folder);
				for (const char* extension : { "model", "materialData", "skeleton", "animset" })
				{
					const auto source = std::filesystem::path("../../Assets/Models/Ground/Ground.model").replace_extension(extension);
					std::ifstream input(source);
					std::ofstream output(folder / source.filename());
					for (std::string line; std::getline(input, line);)
					{
						output << (line.starts_with("DiffuseMapName") ? "DiffuseMapName <none>" : line) << '\n';
					}
				}

				InitializeWorld();
				mWorld.Create("Ground", [&folder](GameObject& object)
				{
					// In front of the camera and facing it
					object.AddComponent<TransformComponent>()->rotation = Quaternion::RotationAxis(Vector3::XAxis, -90.0f * Constants::DegToRad);
					auto* model = object.AddComponent<ModelComponent>();
					model->fileName = (folder / "Ground.model").string();
					model->material.ambient = Colors::Red;
					model->material.specular = Colors::Black;
				});
				std::filesystem::remove_all(folder);
			},
			[&] { mWorld.Render(); },
			[&] { mWorld.Terminate(); }
		}));
		if (IsSkipped()) return;
		EXPECT_TRUE(std::ranges::all_of(SceneState::sPixels, [](uint32_t pixel) { return (pixel & 0x00ffffffu) != 0; })); // not black, whatever the alpha is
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

	// A white ground at the feet of a dancer, which the camera sees from above. The light comes from the left.
	class ShadowSceneTest : public ModelSceneTest
	{
	protected:
		void InitializeGround()
		{
			InitializeWorld();
			mWorld.Create("Ground", [](GameObject& object)
			{
				object.AddComponent<TransformComponent>();
				auto* model = object.AddComponent<ModelComponent>();
				model->fileName = "../../Assets/Models/Ground/Ground.model";
				model->castShadow = false;
				model->material.specular = Colors::Black;
			});
			auto& camera = mWorld.GetService<CameraService>()->GetActiveCamera();
			camera.SetPosition({ 0.0f, 20.0f, -12.0f });
			camera.SetLookAt(Vector3::Zero);
			// Without ambient light, what is in the shadow is black
			mWorld.GetService<RenderService>()->SetDirectionalLight({ { 1.0f, -1.0f, 0.0f }, 0.0f, Colors::Black, Colors::White, Colors::Black });
		}

		// The black pixels at each side of the screen after drawing the world
		struct Result
		{
			size_t left = 0;
			size_t right = 0;
			size_t shadowDrawn = 0;
		};

		Result Draw(const std::function<void()>& setup)
		{
			Result result;
			DrawScene({
				[&]
				{
					InitializeGround();
					setup();
				},
				[&]
				{
					mWorld.Render();
					result.shadowDrawn = mWorld.GetService<RenderService>()->GetShadowDrawnCount();
				},
				[&] { mWorld.Terminate(); }
			});
			constexpr size_t HALF = size_t{ WIDTH } * HEIGHT / 2;
			result.left = HALF - CountPixels(false);
			result.right = HALF - CountPixels(true);
			return result;
		}
	};

	TEST_F(ShadowSceneTest, ModelsCastShadows)
	{
		const Result ground = Draw([] {});
		if (HasFailure() || IsSkipped()) return;
		EXPECT_EQ(ground.left + ground.right, 0u);
		EXPECT_EQ(ground.shadowDrawn, 0u);

		const Result shadow = Draw([&] { CreateDancer(Vector3::Zero, true); });
		EXPECT_EQ(shadow.shadowDrawn, 1u);
		EXPECT_GT(shadow.right, 500u); // away from the light

		const Result off = Draw([&] { CreateDancer(Vector3::Zero, true)->GetComponent<ModelComponent>()->castShadow = false; });
		EXPECT_EQ(off.shadowDrawn, 0u);
		EXPECT_LT(off.right, shadow.right / 2); // only the dark side of the dancer
		EXPECT_EQ(mWorld.GetService<RenderService>()->GetShadowSettings().enabled, true);

		mWorld.GetService<RenderService>()->SetShadowSettings({ .enabled = false });
		const Result disabled = Draw([&] { CreateDancer(Vector3::Zero, true); });
		EXPECT_EQ(disabled.shadowDrawn, 0u);
		EXPECT_EQ(disabled.right, off.right);
	}

	TEST_F(ShadowSceneTest, ModelsOutsideOfTheViewCastShadows)
	{
		size_t drawn = 0;
		const Result result = Draw([&]
		{
			CreateDancer({ -30.0f, 25.0f, 0.0f }, true); // its shadow falls on the center
			CreateDancer({ 200.0f, 0.0f, 0.0f }, true); // too far
			mWorld.Render(); // outside of a frame, it only counts
			drawn = mWorld.GetService<RenderService>()->GetDrawnCount();
		});
		if (HasFailure() || IsSkipped()) return;
		EXPECT_EQ(drawn, 1u); // the ground
		EXPECT_EQ(result.shadowDrawn, 1u);
		EXPECT_GT(result.left + result.right, 500u);
	}

	// A light at the center shines on a small square, which makes a shadow on a wall. The camera is behind the light.
	class LocalShadowSceneTest : public ModelSceneTest
	{
	protected:
		static constexpr float SQUARE_DISTANCE = 4.0f;
		static constexpr float WALL_DISTANCE = 10.0f;
		static constexpr float CAMERA_DISTANCE = 6.0f;

		// A square with sides of 100 units before the scale
		void CreateSquare(const Vector3& position, const Vector3& normal, float scale, bool castShadow)
		{
			mWorld.Create("Square", [&](GameObject& object)
			{
				auto* transform = object.AddComponent<TransformComponent>();
				transform->position = position;
				transform->rotation = Quaternion::RotationFromTo(Vector3::YAxis, normal);
				transform->scale = Vector3(scale);
				auto* model = object.AddComponent<ModelComponent>();
				model->fileName = "../../Assets/Models/Ground/Ground.model";
				model->castShadow = castShadow;
				model->material.specular = Colors::Black;
			});
		}

		RenderService& InitializeScene(const Vector3& direction, const Vector3& squareOffset)
		{
			InitializeWorld(30);
			CreateSquare(direction * SQUARE_DISTANCE + squareOffset, -direction, 0.02f, true);
			CreateSquare(direction * WALL_DISTANCE, -direction, 1.0f, false);
			auto& camera = mWorld.GetService<CameraService>()->GetActiveCamera();
			camera.SetPosition(direction * -CAMERA_DISTANCE);
			camera.SetDirection(direction + Vector3{ 0.0f, 0.0f, direction.y * 0.1f }); // it cannot look straight down
			auto& renderService = *mWorld.GetService<RenderService>();
			renderService.SetDirectionalLight({ Vector3::ZAxis, 0.0f, Colors::Black, Colors::Black, Colors::Black });
			renderService.GetLocalLights().Clear();
			return renderService;
		}

		static PointLight CreatePointLight()
		{
			PointLight light;
			light.range = 60.0f;
			light.castShadow = true;
			return light;
		}

		static SpotLight CreateSpotLight(const Vector3& direction)
		{
			SpotLight light;
			light.range = 60.0f;
			light.direction = direction;
			light.innerAngle = 69.0f * Constants::DegToRad;
			light.outerAngle = 70.0f * Constants::DegToRad;
			light.castShadow = true;
			return light;
		}
	};

	TEST_F(LocalShadowSceneTest, ShadowIsWhereTheLightDoesNotReach)
	{
		const Vector3 directions[] = { Vector3::XAxis, -Vector3::XAxis, Vector3::YAxis, -Vector3::YAxis, Vector3::ZAxis, -Vector3::ZAxis };
		for (const Vector3& direction : directions)
		{
			for (const bool spot : { false, true })
			{
				SCOPED_TRACE(testing::Message() << direction.x << ", " << direction.y << ", " << direction.z << (spot ? " spot" : " point"));
				// Different in each axis, so that a shadow in the wrong place or turned does not fit
				const Vector3 offset{ direction.x != 0.0f ? 0.0f : 1.5f, direction.y != 0.0f ? 0.0f : 0.5f, direction.z != 0.0f ? 0.0f : -0.8f };
				Matrix4 toWorld;
				size_t mapCount = 0;
				const auto draw = [&](bool castShadow)
				{
					DrawScene({
						[&]
						{
							auto& renderService = InitializeScene(direction, offset);
							renderService.SetShadowSettings({ .bias = 0.5f }); // moves the shadow a little
							auto& lights = renderService.GetLocalLights();
							PointLight pointLight = CreatePointLight();
							pointLight.castShadow = castShadow;
							SpotLight spotLight = CreateSpotLight(direction * 3.0f); // any length
							spotLight.castShadow = castShadow;
							EXPECT_TRUE(spot ? lights.Add(spotLight) : lights.Add(pointLight));
						},
						[&]
						{
							mWorld.Render();
							mapCount = mWorld.GetService<RenderService>()->GetLocalShadowMapCount();
							const auto& camera = mWorld.GetService<CameraService>()->GetActiveCamera();
							toWorld = Inverse(camera.GetViewMatrix() * camera.GetPerspectiveMatrix());
						},
						[&] { mWorld.Terminate(); }
					});
				};
				ASSERT_NO_FATAL_FAILURE(draw(false));
				if (IsSkipped()) return;
				EXPECT_EQ(mapCount, 0u);
				const std::vector<uint32_t> lit = SceneState::sPixels;
				ASSERT_NO_FATAL_FAILURE(draw(true));
				EXPECT_EQ(mapCount, 1u); // the other faces have nothing

				const Vector3 eye = direction * -CAMERA_DISTANCE;
				const auto isInSquare = [&](const Vector3& point)
				{
					const Vector3 distance = point - (direction * SQUARE_DISTANCE + offset);
					return std::max({ std::abs(distance.x), std::abs(distance.y), std::abs(distance.z) }) < 1.0f;
				};
				size_t expectedCount = 0;
				size_t wrongCount = 0;
				for (uint32_t i = 0; i < WIDTH * HEIGHT; ++i)
				{
					const Vector3 ndc
					{
						(static_cast<float>(i % WIDTH) + 0.5f) / WIDTH * 2.0f - 1.0f,
						1.0f - (static_cast<float>(i / WIDTH) + 0.5f) / HEIGHT * 2.0f,
						0.5f
					};
					const Vector3 ray = TransformCoord(ndc, toWorld) - eye;
					const auto getPoint = [&](float distance) { return eye + ray * ((CAMERA_DISTANCE + distance) / Dot(ray, direction)); };
					const bool seesSquare = isInSquare(getPoint(SQUARE_DISTANCE));
					const bool expected = !seesSquare && isInSquare(getPoint(WALL_DISTANCE) * (SQUARE_DISTANCE / WALL_DISTANCE));
					expectedCount += expected;
					wrongCount += expected != ((SceneState::sPixels[i] & 0xffu) * 2u < (lit[i] & 0xffu));
				}
				EXPECT_GT(expectedCount, 2000u);
				EXPECT_LT(wrongCount, expectedCount / 10); // the border, which is as wide as the pixels of the map
			}
		}
	}

	TEST_F(LocalShadowSceneTest, MapsGoOnlyToTheLightsThatNeedThem)
	{
		const auto countMaps = [&](const std::function<void(RenderService&)>& setup)
		{
			size_t count = 0;
			DrawScene({
				[&] { setup(InitializeScene(Vector3::ZAxis, Vector3::Zero)); },
				[&]
				{
					mWorld.Render();
					count = mWorld.GetService<RenderService>()->GetLocalShadowMapCount();
				},
				[&] { mWorld.Terminate(); }
			});
			return count;
		};
		const auto addLights = [&](size_t count)
		{
			for (size_t i = 0; i < count; ++i)
			{
				mWorld.Create("Spot", [](GameObject& object)
				{
					object.AddComponent<TransformComponent>();
					auto* light = object.AddComponent<SpotLightComponent>();
					light->range = 20.0f;
					light->castShadow = true;
				});
			}
		};

		EXPECT_EQ(countMaps([](RenderService& service)
		{
			PointLight light = CreatePointLight();
			light.castShadow = false;
			service.GetLocalLights().Add(light);
			light.castShadow = true;
			light.diffuse = Colors::Black;
			service.GetLocalLights().Add(light);
			SpotLight spot = CreateSpotLight(-Vector3::ZAxis); // nothing there
			service.GetLocalLights().Add(spot);
			spot = CreateSpotLight(Vector3::ZAxis);
			spot.outerAngle = Constants::Pi * 0.5f; // does not fit in a map
			service.GetLocalLights().Add(spot);
		}), 0u);
		if (HasFailure() || IsSkipped()) return;

		EXPECT_EQ(countMaps([&](RenderService&) { addLights(LocalLights::MAX_SHADOW_MAPS + 3); }), LocalLights::MAX_SHADOW_MAPS);
		// The point light is the farthest one. There is a map for one of its sides, but it needs more.
		const auto addPointLight = [&](RenderService& service)
		{
			PointLight light = CreatePointLight();
			light.position = { 1.0f, 1.0f, 3.0f };
			light.range = 5.0f;
			service.GetLocalLights().Add(light);
		};
		const size_t sides = countMaps(addPointLight);
		EXPECT_GT(sides, 1u);
		const auto addAll = [&](size_t spots) { return [&, spots](RenderService& service) { addPointLight(service); addLights(spots); }; };
		EXPECT_EQ(countMaps(addAll(LocalLights::MAX_SHADOW_MAPS - sides)), LocalLights::MAX_SHADOW_MAPS);
		EXPECT_EQ(countMaps(addAll(LocalLights::MAX_SHADOW_MAPS - 1)), LocalLights::MAX_SHADOW_MAPS - 1);

		const auto addOne = [&](RenderService&) { addLights(1); };
		auto* renderService = mWorld.GetService<RenderService>();
		EXPECT_EQ(countMaps(addOne), 1u);
		renderService->SetShadowSettings({ .localMapSize = 0 });
		EXPECT_EQ(countMaps(addOne), 0u);
		renderService->SetShadowSettings({ .enabled = false });
		EXPECT_EQ(countMaps(addOne), 0u);
	}

	TEST_F(LocalShadowSceneTest, LitModelsHaveNoShadowOfThemselves)
	{
		// The light is almost at the ground, which also casts shadows. That is where a wrong bias makes stripes.
		size_t black[2]{};
		for (const bool castShadow : { false, true })
		{
			ASSERT_NO_FATAL_FAILURE(DrawScene({
				[&]
				{
					InitializeWorld();
					CreateSquare(Vector3::Zero, Vector3::YAxis, 0.3f, true);
					auto& camera = mWorld.GetService<CameraService>()->GetActiveCamera();
					camera.SetPosition({ 0.0f, 20.0f, -12.0f });
					camera.SetLookAt(Vector3::Zero);
					auto* renderService = mWorld.GetService<RenderService>();
					renderService->SetDirectionalLight({ Vector3::ZAxis, 0.0f, Colors::Black, Colors::Black, Colors::Black });
					PointLight light = CreatePointLight();
					light.position = { 1.0f, 2.0f, 0.5f };
					light.diffuse = Color{ 10.0f, 10.0f, 10.0f, 1.0f };
					light.castShadow = castShadow;
					renderService->GetLocalLights().Clear();
					EXPECT_TRUE(renderService->GetLocalLights().Add(light));
				},
				[&] { mWorld.Render(); },
				[&] { mWorld.Terminate(); }
			}));
			if (IsSkipped()) return;
			black[castShadow] = static_cast<size_t>(std::ranges::count_if(SceneState::sPixels, [](uint32_t pixel) { return (pixel & 0xffu) < 0x80u; }));
		}
		EXPECT_EQ(black[1], black[0]);
	}

	TEST_F(ModelSceneTest, LightsFollowTheirObjects)
	{
		for (const bool spot : { false, true })
		{
			SCOPED_TRACE(spot);
			for (const bool right : { false, true })
			{
				ASSERT_NO_FATAL_FAILURE(DrawScene({
					[&]
					{
						InitializeWorld();
						CreateDancer({ -6.0f, -5.0f, 0.0f }, false);
						CreateDancer({ 6.0f, -5.0f, 0.0f }, false);
						mWorld.GetService<RenderService>()->SetDirectionalLight({ Vector3::ZAxis, 0.0f, Colors::Black, Colors::Black, Colors::Black });
						const GameObjectHandle parent = mWorld.Create("Parent", [](GameObject& object) { object.AddComponent<TransformComponent>(); });
						const GameObjectHandle lamp = mWorld.Create("Lamp", [&](GameObject& object)
						{
							object.AddComponent<TransformComponent>()->position = { 0.0f, 0.0f, -5.0f };
							if (spot)
							{
								object.AddComponent<SpotLightComponent>()->range = 20.0f;
							}
							else
							{
								object.AddComponent<PointLightComponent>()->range = 9.0f;
							}
						});
						lamp->SetParent(parent);
						// The point light moves with the parent, and the spot light turns with it
						auto* transform = parent->GetComponent<TransformComponent>();
						const float side = right ? 1.0f : -1.0f;
						if (spot)
						{
							transform->position = { 0.0f, 0.0f, -2.0f };
							transform->rotation = Quaternion::RotationAxis(Vector3::YAxis, side * Constants::Pi / 4.0f);
							lamp->GetComponent<TransformComponent>()->position = Vector3::Zero;
							lamp->GetComponent<SpotLightComponent>()->range = 20.0f;
						}
						else
						{
							transform->position.x = side * 6.0f;
						}
					},
					[&] { mWorld.Render(); },
					[&] { mWorld.Terminate(); }
				}));
				if (IsSkipped()) return;
				EXPECT_EQ(CountPixels(!right), 0u);
				EXPECT_GT(CountPixels(right), 300u);
			}
		}
	}

	TEST_F(ModelSceneTest, EachModelReceivesTheClosestLights)
	{
		for (const bool enabled : { true, false })
		{
			ASSERT_NO_FATAL_FAILURE(DrawScene({
				[&]
				{
					InitializeWorld();
					CreateDancer({ -6.0f, -5.0f, 0.0f }, false);
					auto* renderService = mWorld.GetService<RenderService>();
					renderService->SetDirectionalLight({ Vector3::ZAxis, 0.0f, Colors::Black, Colors::Black, Colors::Black });
					// More weak lights than an object can have, and then a close one that replaces one of them
					renderService->GetLocalLights().Clear();
					PointLight weak;
					weak.position = { 8.0f, 0.0f, -5.0f };
					weak.range = 20.0f;
					weak.diffuse = Colors::Black;
					while (renderService->GetLocalLights().Add(weak)) {}
					mWorld.Create("Lamp", [&](GameObject& object)
					{
						object.AddComponent<TransformComponent>()->position = { -6.0f, 0.0f, -5.0f };
						auto* light = object.AddComponent<PointLightComponent>();
						light->range = 20.0f;
						light->enabled = enabled;
					});
				},
				[&] { mWorld.Render(); },
				[&] { mWorld.Terminate(); }
			}));
			if (IsSkipped()) return;
			if (enabled)
			{
				EXPECT_GT(CountPixels(false), 1000u);
			}
			else
			{
				EXPECT_EQ(CountPixels(false), 0u);
			}
		}
	}

	TEST_F(ModelSceneTest, ReadsTheLightsOfATemplate)
	{
		const auto path = std::filesystem::temp_directory_path() / "OmegaLightSceneTest.json";
		ASSERT_NO_FATAL_FAILURE(DrawScene({
			[&]
			{
				InitializeWorld(); // the App registered the components
				std::ofstream(path) << R"({ "GameObject": { "Components": {
					"TransformComponent": { "Position": { "x": 1, "y": 2, "z": 3 }, "Rotation": { "XDegree": 90, "YDegree": 0, "ZDegree": 0 } },
					"PointLightComponent": { "Diffuse": { "x": 1, "y": 0.5, "z": 0, "w": 1 }, "Range": 7, "Enabled": false },
					"SpotLightComponent": { "Range": 8, "InnerDegree": 10, "OuterDegree": 45, "CastShadow": true }
				} } })";
				const GameObjectHandle object = mWorld.Create(path, "Lamp");
				std::filesystem::remove(path);
				ASSERT_TRUE(object.IsValid());
				const auto* component = object->GetComponent<PointLightComponent>();
				EXPECT_FALSE(component->enabled);
				const PointLight point = component->GetLight();
				EXPECT_FLOAT_EQ(point.position.y, 2.0f);
				EXPECT_FLOAT_EQ(point.range, 7.0f);
				EXPECT_FLOAT_EQ(point.diffuse.y, 0.5f);
				EXPECT_FALSE(point.castShadow);
				const SpotLight spot = object->GetComponent<SpotLightComponent>()->GetLight();
				EXPECT_TRUE(spot.castShadow);
				EXPECT_FLOAT_EQ(spot.position.x, 1.0f);
				EXPECT_NEAR(spot.direction.y, -1.0f, 1e-5f); // the Z axis, turned down
				EXPECT_NEAR(spot.direction.z, 0.0f, 1e-5f);
				EXPECT_FLOAT_EQ(spot.innerAngle, 10.0f * Constants::DegToRad);
				EXPECT_FLOAT_EQ(spot.outerAngle, 45.0f * Constants::DegToRad);
			},
			[&] { mWorld.Render(); },
			[&] { mWorld.Terminate(); }
		}));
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

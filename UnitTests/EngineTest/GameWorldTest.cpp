#include <OmegaEngine/Inc/Omega.h>
#include <gtest/gtest.h>

#include <fstream>

using namespace Omega;
using namespace Omega::Math;

namespace EngineTest
{
	class CounterService final : public Service
	{
	public:
		META_DERIVED_DECLARE

		void Update(float) override { ++updates; }

		int updates = 0;
	};
}

META_DERIVED_BEGIN(EngineTest::CounterService, Service)
META_NO_FIELD
META_CLASS_END

namespace EngineTest
{
	class GameWorldTest : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			Core::StaticMetaRegister();
			Math::StaticMetaRegister();
			META_REGISTER(TransformComponent);
			META_REGISTER(ColliderComponent);

			// One file for each test, because ctest can run them at the same time
			const std::string name = ::testing::UnitTest::GetInstance()->current_test_info()->name();
			mTemplate = std::filesystem::temp_directory_path() / ("OmegaGameWorldTest" + name + ".json");
			std::ofstream(mTemplate) << R"({ "GameObject": { "Components": {
				"TransformComponent": { "Position": { "x": 5, "y": 1, "z": -2 } },
				"ColliderComponent": { "Center": { "x": 0, "y": 1, "z": 0 }, "Extend": { "x": 3, "y": 1, "z": 4 } }
			} } })";
		}

		void TearDown() override
		{
			std::filesystem::remove(mTemplate);
		}

		std::filesystem::path mTemplate;
	};

	TEST_F(GameWorldTest, CreatesObjectsFromTemplates)
	{
		GameWorld world;
		world.Initialize(2);
		const GameObjectHandle handle = world.Create(mTemplate, "Box");
		ASSERT_TRUE(handle.IsValid());
		EXPECT_TRUE(world.Find("Box") == handle);
		EXPECT_FALSE(world.Find("Other").IsValid());

		const auto* transform = handle->GetComponent<TransformComponent>();
		ASSERT_NE(transform, nullptr);
		EXPECT_FLOAT_EQ(transform->position.x, 5.0f);
		EXPECT_FLOAT_EQ(transform->position.z, -2.0f);

		const auto* collider = handle->GetComponent<ColliderComponent>();
		ASSERT_NE(collider, nullptr);
		EXPECT_FLOAT_EQ(collider->GetAABB().center.y, 2.0f);
		EXPECT_FLOAT_EQ(collider->GetAABB().extend.z, 4.0f);
		world.Terminate();
	}

	TEST_F(GameWorldTest, DestroyedObjectsInvalidateTheirHandles)
	{
		GameWorld world;
		world.Initialize(1);
		const GameObjectHandle first = world.Create(mTemplate, "First");
		EXPECT_FALSE(world.Create(mTemplate, "NoSpace").IsValid());
		world.Update(0.1f);
		world.Destroy(first);
		EXPECT_FALSE(first.IsValid());
		EXPECT_FALSE(world.Find("First").IsValid());

		// The space is free again
		const GameObjectHandle second = world.Create(mTemplate, "Second");
		EXPECT_TRUE(second.IsValid());
		EXPECT_FALSE(first.IsValid());
		world.Terminate();
	}

	TEST_F(GameWorldTest, MissingTemplateGivesNoObject)
	{
		GameWorld world;
		world.Initialize(1);
		EXPECT_FALSE(world.Create("Missing.json", "Missing").IsValid());
		EXPECT_TRUE(world.Create(mTemplate, "Box").IsValid()); // nothing was lost
		world.Terminate();
	}

	TEST_F(GameWorldTest, CameraServiceFindsCameras)
	{
		GameWorld world;
		auto* cameras = world.AddService<CameraService>();
		world.Initialize(1);
		EXPECT_EQ(std::as_const(world).GetService<CameraService>(), cameras);
		EXPECT_EQ(cameras->FindCamera("Default"), &cameras->GetActiveCamera());
		auto* camera = cameras->AddCamera("Light");
		cameras->SetActiveCamera("Light");
		EXPECT_EQ(&cameras->GetActiveCamera(), camera);
		EXPECT_EQ(cameras->FindCamera("Missing"), nullptr);
		world.Terminate();
	}

	TEST_F(GameWorldTest, FindsEachServiceByItsType)
	{
		GameWorld world;
		auto* cameras = world.AddService<CameraService>();
		EXPECT_EQ(world.GetService<CounterService>(), nullptr);
		auto* counter = world.AddService<CounterService>();
		world.Initialize(1);

		EXPECT_EQ(world.GetService<CameraService>(), cameras);
		ASSERT_EQ(world.GetService<CounterService>(), counter);
		world.GetService<CounterService>()->updates = 10;
		world.Update(0.1f);
		EXPECT_EQ(counter->updates, 11);
		world.Terminate();
	}

	TEST(GameObjectTest, AddsComponentsByTheirType)
	{
		GameObject gameObject;
		auto* transform = gameObject.AddComponent<TransformComponent>();
		auto* collider = gameObject.AddComponent<ColliderComponent>();
		ASSERT_NE(transform, nullptr);
		ASSERT_NE(collider, nullptr);
		EXPECT_EQ(gameObject.GetComponent<TransformComponent>(), transform);
		EXPECT_EQ(gameObject.GetComponent<ColliderComponent>(), collider);
		EXPECT_EQ(&transform->GetOwner(), &gameObject);

		transform->position = { 5.0f, 0.0f, 0.0f };
		collider->center = { 0.0f, 1.0f, 0.0f };
		gameObject.Initialize();
		EXPECT_FLOAT_EQ(collider->GetAABB().center.x, 5.0f);
		EXPECT_FLOAT_EQ(collider->GetAABB().center.y, 1.0f);
		gameObject.Terminate();
	}
}

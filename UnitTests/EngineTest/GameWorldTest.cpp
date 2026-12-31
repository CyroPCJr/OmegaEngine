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

	// Creates one object in its first update, which does the same
	class SpawnerComponent final : public Component
	{
	public:
		META_DERIVED_DECLARE

		void Update(float) override
		{
			if (const int next = std::exchange(remaining, 0) - 1; next >= 0)
			{
				GetOwner().GetWorld().Create("Object" + std::to_string(49 - next), [next](GameObject& object)
				{
					object.AddComponent<SpawnerComponent>()->remaining = next;
				});
			}
		}

		int remaining = 0;
	};
}

META_DERIVED_BEGIN(EngineTest::CounterService, Service)
META_NO_FIELD
META_CLASS_END

META_DERIVED_BEGIN(EngineTest::SpawnerComponent, Component)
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

	TEST_F(GameWorldTest, CreatesObjectsWithoutATemplate)
	{
		GameWorld world;
		world.Initialize(1);
		const GameObjectHandle handle = world.Create("Box", [&](GameObject& object)
		{
			EXPECT_EQ(&object.GetWorld(), &world);
			object.AddComponent<ColliderComponent>()->center = { 0.0f, 1.0f, 0.0f };
			object.AddComponent<TransformComponent>()->position = { 5.0f, 0.0f, 0.0f };
		});
		ASSERT_TRUE(handle.IsValid());
		EXPECT_TRUE(world.Find("Box") == handle);
		EXPECT_FLOAT_EQ(handle->GetComponent<ColliderComponent>()->GetAABB().center.x, 5.0f);

		bool called = false;
		EXPECT_FALSE(world.Create("NoSpace", [&](GameObject&) { called = true; }).IsValid());
		EXPECT_FALSE(called);
		world.Terminate();
	}

	TEST_F(GameWorldTest, ObjectsCanCreateOthersDuringTheUpdate)
	{
		GameWorld world;
		world.Initialize(50);
		world.Create("Object0", [](GameObject& object) { object.AddComponent<SpawnerComponent>()->remaining = 49; });
		world.Update(0.1f); // each object creates the next one
		EXPECT_TRUE(world.Find("Object49").IsValid());
		world.Terminate();
	}

	TEST_F(GameWorldTest, ChildrenFollowTheirParents)
	{
		GameWorld world;
		world.Initialize(3);
		const auto addTransform = [](GameObject& object) { object.AddComponent<TransformComponent>(); };
		const GameObjectHandle arm = world.Create("Arm", addTransform);
		const GameObjectHandle group = world.Create("Group", [&](GameObject& object) { object.SetParent(arm); }); // has no transform
		const GameObjectHandle hand = world.Create("Hand", [&](GameObject& object)
		{
			addTransform(object);
			object.AddComponent<ColliderComponent>();
			EXPECT_TRUE(object.SetParent(group));
		});
		ASSERT_EQ(group->GetChildren().size(), 1u);
		EXPECT_TRUE(hand->GetParent() == group);

		auto* armTransform = arm->GetComponent<TransformComponent>();
		armTransform->position = { 10.0f, 0.0f, 0.0f };
		armTransform->rotation = Quaternion::RotationAxis(Vector3::YAxis, 90.0f * Constants::DegToRad); // Z turns to X
		armTransform->scale = Vector3(2.0f);
		auto* handTransform = hand->GetComponent<TransformComponent>();
		handTransform->position = { 0.0f, 0.0f, 3.0f };
		handTransform->rotation = Quaternion::RotationAxis(Vector3::XAxis, 90.0f * Constants::DegToRad); // Y turns to Z
		EXPECT_NEAR(handTransform->GetWorldPosition().x, 16.0f, 1e-4f);
		EXPECT_NEAR(handTransform->GetWorldPosition().z, 0.0f, 1e-4f);
		// The rotation of the matrix, without its scale of 2
		const Vector3 up = GetUp(Matrix4::RotationQuaternion(handTransform->GetWorldRotation()));
		EXPECT_NEAR(up.x, 1.0f, 1e-5f);
		EXPECT_NEAR(GetUp(handTransform->GetWorldMatrix()).x, 2.0f, 1e-5f);
		const auto* collider = hand->GetComponent<ColliderComponent>();
		EXPECT_NEAR(collider->GetOBB().center.x, 16.0f, 1e-4f);
		EXPECT_NEAR(collider->GetOBB().extend.x, 2.0f, 1e-5f);

		handTransform->SetWorldPose({ 1.0f, 2.0f, 3.0f }, Quaternion::Identity);
		EXPECT_NEAR(handTransform->GetWorldPosition().x, 1.0f, 1e-4f);
		EXPECT_NEAR(handTransform->GetWorldPosition().y, 2.0f, 1e-4f);
		EXPECT_NEAR(handTransform->GetWorldPosition().z, 3.0f, 1e-4f);
		EXPECT_NEAR(std::abs(handTransform->GetWorldRotation().w), 1.0f, 1e-5f);

		EXPECT_TRUE(hand->SetParent(GameObjectHandle()));
		EXPECT_FALSE(hand->GetParent().IsValid());
		EXPECT_TRUE(group->GetChildren().empty());
		EXPECT_TRUE(handTransform->GetWorldPosition() == handTransform->position);
		world.Terminate();
	}

	TEST_F(GameWorldTest, AnObjectCannotBeItsOwnAncestor)
	{
		GameWorld world;
		world.Initialize(2);
		const auto setup = [](GameObject&) {};
		const GameObjectHandle parent = world.Create("Parent", setup);
		const GameObjectHandle child = world.Create("Child", setup);
		EXPECT_TRUE(child->SetParent(parent));
		EXPECT_FALSE(parent->SetParent(child));
		EXPECT_FALSE(parent->SetParent(parent));
		EXPECT_TRUE(child->GetParent() == parent);
		EXPECT_FALSE(parent->GetParent().IsValid());
		world.Terminate();
	}

	TEST_F(GameWorldTest, DestroyingAParentDestroysItsChildren)
	{
		GameWorld world;
		world.Initialize(4);
		const auto setup = [](GameObject&) {};
		const GameObjectHandle root = world.Create("Root", setup);
		const GameObjectHandle middle = world.Create("Middle", setup);
		const GameObjectHandle leaf = world.Create("Leaf", setup);
		const GameObjectHandle other = world.Create("Other", setup);
		middle->SetParent(root);
		leaf->SetParent(middle);
		other->SetParent(root);

		world.Destroy(middle);
		EXPECT_FALSE(leaf.IsValid());
		EXPECT_TRUE(other.IsValid());
		ASSERT_EQ(root->GetChildren().size(), 1u);
		EXPECT_TRUE(root->GetChildren()[0] == other);

		world.Update(0.1f);
		world.Terminate(); // destroys the ones that are left in any order
		EXPECT_FALSE(other.IsValid());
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

	TEST(ColliderComponentTest, FollowsTheTransform)
	{
		GameObject gameObject;
		auto* transform = gameObject.AddComponent<TransformComponent>();
		auto* collider = gameObject.AddComponent<ColliderComponent>();
		collider->center = { 0.0f, 0.0f, 1.0f };
		collider->extend = { 1.0f, 2.0f, 3.0f };
		gameObject.Initialize();
		EXPECT_FLOAT_EQ(collider->GetOBB().center.z, 1.0f);
		EXPECT_FLOAT_EQ(collider->GetAABB().extend.z, 3.0f);

		transform->position = { 10.0f, 0.0f, 0.0f };
		transform->rotation = Quaternion::RotationAxis(Vector3::YAxis, 90.0f * Constants::DegToRad); // Z turns to X
		transform->scale = { 1.0f, 1.0f, 2.0f };
		const OBB obb = collider->GetOBB();
		EXPECT_NEAR(obb.center.x, 12.0f, 1e-5f);
		EXPECT_NEAR(obb.center.z, 0.0f, 1e-5f);
		EXPECT_FLOAT_EQ(obb.extend.z, 6.0f);
		const AABB aabb = collider->GetAABB();
		EXPECT_NEAR(aabb.center.x, 12.0f, 1e-5f);
		EXPECT_NEAR(aabb.extend.x, 6.0f, 1e-5f);
		EXPECT_NEAR(aabb.extend.y, 2.0f, 1e-5f);
		EXPECT_NEAR(aabb.extend.z, 1.0f, 1e-5f);
		EXPECT_FLOAT_EQ(collider->GetSphere().radius, 6.0f);
		gameObject.Terminate();
	}
}

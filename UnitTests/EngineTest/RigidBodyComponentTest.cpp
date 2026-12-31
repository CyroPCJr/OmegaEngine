#include <OmegaEngine/Inc/Omega.h>
#include <gtest/gtest.h>

#include <fstream>

using namespace Omega;
using namespace Omega::Math;

namespace EngineTest
{
	class RigidBodyComponentTest : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			mPhysics = mWorld.AddService<PhysicsService>();
			mWorld.Initialize(10);
			mPhysics->GetPhysicsWorld().AddStaticPlane({ Vector3::YAxis, 0.0f });
		}

		void TearDown() override { mWorld.Terminate(); }

		// A cube of size 2, with the position of the object in the middle of its bottom
		GameObjectHandle CreateCube(const Vector3& position, float mass, bool sphere = false)
		{
			return mWorld.Create("Cube", [&](GameObject& object)
			{
				auto* body = object.AddComponent<RigidBodyComponent>();
				body->mass = mass;
				body->sphere = sphere;
				object.AddComponent<ColliderComponent>()->center = { 0.0f, 1.0f, 0.0f };
				object.AddComponent<TransformComponent>()->position = position;
			});
		}

		void Simulate(float seconds)
		{
			for (float time = 0.0f; time < seconds; time += 1.0f / 60.0f)
			{
				mWorld.Update(1.0f / 60.0f);
			}
		}

		static Vector3 GetPosition(GameObjectHandle object) { return object->GetComponent<TransformComponent>()->GetWorldPosition(); }

		GameWorld mWorld;
		PhysicsService* mPhysics = nullptr;
	};

	TEST_F(RigidBodyComponentTest, FallsToTheGround)
	{
		const GameObjectHandle box = CreateCube({ 0.0f, 3.0f, 0.0f }, 1.0f);
		const GameObjectHandle ball = CreateCube({ 10.0f, 3.0f, 0.0f }, 1.0f, true);
		Simulate(0.5f);
		EXPECT_LT(GetPosition(box).y, 2.5f);
		EXPECT_GT(GetPosition(box).y, 1.0f);
		Simulate(3.0f);
		EXPECT_NEAR(GetPosition(box).y, 0.0f, 0.05f);
		EXPECT_NEAR(GetPosition(ball).y, 0.0f, 0.05f);
		EXPECT_NEAR(box->GetComponent<ColliderComponent>()->GetOBB().center.y, 1.0f, 0.05f);
	}

	TEST_F(RigidBodyComponentTest, WithoutMassItHoldsTheOthers)
	{
		const GameObjectHandle platform = CreateCube({ 0.0f, 5.0f, 0.0f }, 0.0f);
		const GameObjectHandle box = CreateCube({ 0.0f, 8.0f, 0.0f }, 1.0f);
		Simulate(3.0f);
		EXPECT_FLOAT_EQ(GetPosition(platform).y, 5.0f);
		EXPECT_NEAR(GetPosition(box).y, 7.0f, 0.05f);

		platform->GetComponent<RigidBodyComponent>()->GetRigidBody()->linearVelocity = { 0.0f, 1.0f, 0.0f };
		Simulate(1.0f);
		EXPECT_NEAR(GetPosition(platform).y, 6.0f, 0.05f);
		EXPECT_NEAR(GetPosition(box).y, 8.0f, 0.1f);
	}

	TEST_F(RigidBodyComponentTest, ChangingTheTransformMovesTheBody)
	{
		const GameObjectHandle box = CreateCube({ 0.0f, 0.0f, 0.0f }, 1.0f);
		Simulate(1.0f);
		box->GetComponent<TransformComponent>()->position = { 20.0f, 3.0f, 0.0f };
		mWorld.Update(1.0f / 60.0f);
		EXPECT_NEAR(GetPosition(box).x, 20.0f, 0.01f);
		EXPECT_NEAR(GetPosition(box).y, 3.0f, 0.05f);
		EXPECT_NEAR(box->GetComponent<RigidBodyComponent>()->GetRigidBody()->position.y, 4.0f, 0.05f);
	}

	TEST_F(RigidBodyComponentTest, OnlyBodiesWithoutMassFollowTheirParent)
	{
		const GameObjectHandle parent = mWorld.Create("Parent", [](GameObject& object) { object.AddComponent<TransformComponent>(); });
		const GameObjectHandle platform = CreateCube({ 0.0f, 5.0f, 0.0f }, 0.0f);
		const GameObjectHandle box = CreateCube({ 10.0f, 0.0f, 0.0f }, 1.0f);
		platform->SetParent(parent);
		box->SetParent(parent);
		auto* transform = parent->GetComponent<TransformComponent>();
		for (int i = 0; i < 60; ++i)
		{
			transform->position.z += 0.1f;
			mWorld.Update(1.0f / 60.0f);
		}
		EXPECT_NEAR(platform->GetComponent<RigidBodyComponent>()->GetRigidBody()->position.z, 6.0f, 0.01f);
		EXPECT_NEAR(GetPosition(platform).z, 6.0f, 0.01f);
		EXPECT_NEAR(GetPosition(box).z, 0.0f, 0.01f);
	}

	TEST_F(RigidBodyComponentTest, AFallingParentDoesNotMoveTheBodyOfItsChildTwice)
	{
		// The child comes first in the list
		const GameObjectHandle child = CreateCube({ 5.0f, 100.0f, 0.0f }, 1.0f);
		const GameObjectHandle parent = CreateCube({ 0.0f, 100.0f, 0.0f }, 1.0f);
		child->GetComponent<TransformComponent>()->position = { 5.0f, 0.0f, 0.0f };
		child->SetParent(parent);
		Simulate(1.0f);
		EXPECT_LT(GetPosition(parent).y, 97.0f);
		EXPECT_NEAR(GetPosition(child).y, GetPosition(parent).y, 0.01f);
	}

	TEST_F(RigidBodyComponentTest, DestroyingTheObjectRemovesTheBody)
	{
		const GameObjectHandle box = CreateCube(Vector3::Zero, 1.0f);
		EXPECT_EQ(mPhysics->GetPhysicsWorld().GetRigidBodies().size(), 1u);
		mWorld.Destroy(box);
		EXPECT_TRUE(mPhysics->GetPhysicsWorld().GetRigidBodies().empty());
		mWorld.Update(0.1f);
	}

	TEST_F(RigidBodyComponentTest, ReadsTheTemplate)
	{
		Core::StaticMetaRegister();
		Math::StaticMetaRegister();
		META_REGISTER(TransformComponent);
		META_REGISTER(ColliderComponent);
		META_REGISTER(RigidBodyComponent);
		const auto path = std::filesystem::temp_directory_path() / "OmegaRigidBodyComponentTest.json";
		std::ofstream(path) << R"({ "GameObject": { "Components": {
			"RigidBodyComponent": { "Mass": 4, "Bounce": 0.5, "Friction": 0.25, "Sphere": true },
			"TransformComponent": { "Position": { "x": 0, "y": 9, "z": 0 } },
			"ColliderComponent": { "Extend": { "x": 2, "y": 2, "z": 2 } }
		} } })";
		const GameObjectHandle ball = mWorld.Create(path, "Ball");
		std::filesystem::remove(path);
		ASSERT_TRUE(ball.IsValid());
		const auto* body = ball->GetComponent<RigidBodyComponent>()->GetRigidBody();
		ASSERT_NE(body, nullptr);
		EXPECT_EQ(body->shape, Physics::RigidBody::Shape::Sphere);
		EXPECT_FLOAT_EQ(body->radius, 2.0f);
		EXPECT_FLOAT_EQ(body->invMass, 0.25f);
		EXPECT_FLOAT_EQ(body->bounce, 0.5f);
		EXPECT_FLOAT_EQ(body->friction, 0.25f);
		EXPECT_FLOAT_EQ(body->position.y, 9.0f);
	}
}

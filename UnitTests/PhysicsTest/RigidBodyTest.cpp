#include <Physics/Inc/Physics.h>
#include <Physics/Inc/Particle.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <random>
#include <vector>

using namespace Omega::Math;
using namespace Omega::Physics;

namespace PhysicsTest
{
	class RigidBodyTest : public ::testing::Test
	{
	protected:
		static constexpr float TIME_STEP = 1.0f / 64.0f; // a power of two, so the sums of time steps are exact

		void SetUp() override
		{
			UseGravity(-9.8f);
		}

		void UseGravity(float gravity)
		{
			PhysicsWorld::Settings settings;
			settings.timeStep = TIME_STEP;
			settings.gravity = { 0.0f, gravity, 0.0f };
			mWorld.Initilize(settings);
		}

		void Step(int count)
		{
			for (int i = 0; i < count; ++i)
			{
				mWorld.Update(TIME_STEP);
			}
		}

		void AddFloor()
		{
			mWorld.AddStaticPlane({ Vector3::YAxis, 0.0f });
		}

		RigidBody& AddSphere(const Vector3& position, float radius = 1.0f, float mass = 1.0f)
		{
			return mWorld.AddRigidBody(RigidBody::CreateSphere({ position, radius }, mass));
		}

		RigidBody& AddBox(const Vector3& position, const Vector3& extend = Vector3::One, float mass = 1.0f, const Quaternion& rotation = Quaternion::Identity)
		{
			return mWorld.AddRigidBody(RigidBody::CreateBox({ rotation, position, extend }, mass));
		}

		// How much the box is turned from having one of its faces up
		static float GetTilt(const RigidBody& box)
		{
			const Matrix4 axes = Matrix4::RotationQuaternion(box.rotation);
			return 1.0f - Max(Max(Abs(GetRight(axes).y), Abs(GetUp(axes).y)), Abs(GetForward(axes).y));
		}

		PhysicsWorld mWorld;
	};

	TEST_F(RigidBodyTest, FallsWithGravity)
	{
		const RigidBody& body = AddBox({ 0.0f, 100.0f, 0.0f });
		Step(64);
		EXPECT_NEAR(body.linearVelocity.y, -9.8f, 0.001f);
		EXPECT_NEAR(body.position.y, 100.0f - 4.9f, 0.1f);
		EXPECT_FLOAT_EQ(body.rotation.w, 1.0f);
	}

	TEST_F(RigidBodyTest, TurnsAroundTheAxisOfTheAngularVelocity)
	{
		UseGravity(0.0f);
		RigidBody& body = AddBox(Vector3::Zero);
		body.angularVelocity = { 0.0f, 0.0f, Constants::Pi * 0.5f }; // a quarter of a turn per second
		Step(64);
		const Vector3 right = GetRight(Matrix4::RotationQuaternion(body.rotation));
		EXPECT_NEAR(right.x, 0.0f, 0.001f);
		EXPECT_NEAR(right.y, 1.0f, 0.001f); // the same direction as in GetVelocityAt
		EXPECT_GT(body.GetVelocityAt({ 1.0f, 0.0f, 0.0f }).y, 0.0f);
	}

	TEST_F(RigidBodyTest, ImpulseOutsideTheCenterTurnsTheBody)
	{
		RigidBody body = RigidBody::CreateBox({ Quaternion::Identity, Vector3::Zero, { 1.0f, 2.0f, 3.0f } }, 2.0f);
		body.ApplyImpulse({ 0.0f, 4.0f, 0.0f }, { 1.0f, 0.0f, 0.0f });
		EXPECT_FLOAT_EQ(body.linearVelocity.y, 2.0f);
		// The inertia around Z is m / 3 * (1 + 4)
		EXPECT_NEAR(body.angularVelocity.z, 4.0f / (2.0f / 3.0f * 5.0f), 0.0001f);

		RigidBody fixed = RigidBody::CreateSphere({ Vector3::Zero, 1.0f }, 0.0f);
		fixed.ApplyImpulse({ 5.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f });
		EXPECT_EQ(fixed.linearVelocity, Vector3::Zero);
		EXPECT_EQ(fixed.angularVelocity, Vector3::Zero);
	}

	TEST_F(RigidBodyTest, BodiesRestOnThePlaneAndOnTheBox)
	{
		AddFloor();
		mWorld.AddStaticOBB({ Quaternion::Identity, { 20.0f, 0.0f, 0.0f }, { 5.0f, 1.0f, 5.0f } });
		const RigidBody& sphere = AddSphere({ 0.0f, 3.0f, 0.0f });
		const RigidBody& box = AddBox({ 5.0f, 3.0f, 0.0f }, { 1.0f, 0.5f, 1.0f });
		const RigidBody& sphereOnBox = AddSphere({ 18.0f, 4.0f, 0.0f });
		const RigidBody& boxOnBox = AddBox({ 22.0f, 4.0f, 0.0f });
		Step(640);

		EXPECT_NEAR(sphere.position.y, 1.0f, 0.02f);
		EXPECT_NEAR(box.position.y, 0.5f, 0.02f);
		EXPECT_NEAR(sphereOnBox.position.y, 2.0f, 0.02f);
		EXPECT_NEAR(boxOnBox.position.y, 2.0f, 0.02f);
		for (const auto& body : mWorld.GetRigidBodies())
		{
			EXPECT_NEAR(Magnitude(body->linearVelocity), 0.0f, 0.01f);
			EXPECT_NEAR(Magnitude(body->angularVelocity), 0.0f, 0.01f);
		}
	}

	TEST_F(RigidBodyTest, TiltedBoxFallsOnAFace)
	{
		AddFloor();
		const RigidBody& box = AddBox({ 0.0f, 4.0f, 0.0f }, Vector3::One, 1.0f, Quaternion::RotationAxis(Normalize(Vector3{ 1.0f, 0.3f, 0.6f }), 0.5f));
		Step(960);
		EXPECT_LT(GetTilt(box), 0.001f);
		EXPECT_NEAR(box.position.y, 1.0f, 0.02f);
		EXPECT_NEAR(Magnitude(box.linearVelocity), 0.0f, 0.02f);
	}

	TEST_F(RigidBodyTest, StackOfBoxesStaysUp)
	{
		AddFloor();
		std::vector<const RigidBody*> boxes;
		for (int i = 0; i < 5; ++i)
		{
			boxes.push_back(&AddBox({ 0.0f, 0.5f + (1.05f * static_cast<float>(i)), 0.0f }, Vector3(0.5f)));
		}
		Step(1280);
		for (size_t i = 0; i < boxes.size(); ++i)
		{
			// The fall moves the boxes a little to the side, but then they must be completely still
			EXPECT_NEAR(boxes[i]->position.x, 0.0f, 0.05f) << i;
			EXPECT_NEAR(boxes[i]->position.y, 0.5f + static_cast<float>(i), 0.05f) << i;
			EXPECT_NEAR(boxes[i]->position.z, 0.0f, 0.05f) << i;
			EXPECT_NEAR(Magnitude(boxes[i]->linearVelocity), 0.0f, 0.001f) << i;
			EXPECT_NEAR(Magnitude(boxes[i]->angularVelocity), 0.0f, 0.001f) << i;
		}
	}

	TEST_F(RigidBodyTest, SpheresExchangeVelocitiesAndBoxesPush)
	{
		UseGravity(0.0f);
		RigidBody& sphereA = AddSphere({ -3.0f, 0.0f, 0.0f });
		RigidBody& sphereB = AddSphere(Vector3::Zero);
		sphereA.linearVelocity.x = 4.0f;
		sphereA.bounce = 1.0f;
		sphereB.bounce = 1.0f;

		RigidBody& boxA = AddBox({ -3.0f, 10.0f, 0.0f }, Vector3::One, 3.0f);
		RigidBody& boxB = AddBox({ 0.0f, 10.0f, 0.0f });
		boxA.linearVelocity.x = 4.0f;
		boxA.bounce = 0.0f;
		Step(64);

		EXPECT_NEAR(sphereA.linearVelocity.x, 0.0f, 0.001f);
		EXPECT_NEAR(sphereB.linearVelocity.x, 4.0f, 0.001f);
		EXPECT_NEAR(boxA.linearVelocity.x, 3.0f, 0.01f); // 3 * 4 / (3 + 1)
		EXPECT_NEAR(boxB.linearVelocity.x, 3.0f, 0.01f);
	}

	TEST_F(RigidBodyTest, FrictionDecidesIfTheBoxSlides)
	{
		const Quaternion slope = Quaternion::RotationAxis(Vector3::ZAxis, 20.0f * Constants::DegToRad);
		mWorld.AddStaticOBB({ slope, Vector3::Zero, { 50.0f, 1.0f, 50.0f } });
		const Vector3 up = GetUp(Matrix4::RotationQuaternion(slope));
		RigidBody& rough = AddBox((up * 2.0f) + Vector3{ 0.0f, 0.0f, -5.0f }, Vector3::One, 1.0f, slope);
		RigidBody& smooth = AddBox((up * 2.0f) + Vector3{ 0.0f, 0.0f, 5.0f }, Vector3::One, 1.0f, slope);
		const Vector3 start = rough.position;
		rough.friction = 0.6f; // tan(20) is 0.36
		smooth.friction = 0.1f;
		Step(128);
		EXPECT_LT(Distance(rough.position, start), 0.05f);
		// a = g * (sin(20) - 0.1 * cos(20)), for two seconds
		EXPECT_NEAR(Magnitude(smooth.linearVelocity), 2.0f * 9.8f * (0.3420f - 0.0940f), 0.1f);
	}

	TEST_F(RigidBodyTest, SphereRollsWithFriction)
	{
		AddFloor();
		RigidBody& sphere = AddSphere({ 0.0f, 1.0f, 0.0f });
		sphere.linearVelocity.x = 7.0f;
		Step(256);
		// A sphere that starts to slide ends up rolling at 5/7 of the speed
		EXPECT_NEAR(sphere.linearVelocity.x, 5.0f, 0.05f);
		EXPECT_NEAR(sphere.angularVelocity.z, -5.0f, 0.05f);
	}

	TEST_F(RigidBodyTest, BodyWithoutMassMovesOthersButIsNotMoved)
	{
		RigidBody& platform = AddBox(Vector3::Zero, { 5.0f, 0.5f, 5.0f }, 0.0f);
		platform.linearVelocity.y = 1.0f;
		const RigidBody& box = AddBox({ 0.0f, 1.5f, 0.0f });
		Step(128);
		EXPECT_FLOAT_EQ(platform.position.y, 2.0f);
		EXPECT_FLOAT_EQ(platform.linearVelocity.y, 1.0f);
		EXPECT_NEAR(box.position.y, 3.5f, 0.05f);
	}

	TEST_F(RigidBodyTest, ParticlesRestOnBodiesAndPushThem)
	{
		AddFloor();
		AddBox({ 0.0f, 1.0f, 0.0f }, Vector3::One, 10.0f);
		Particle& resting = mWorld.GetParticleManager().AddParticle({ 0.0f, 3.0f, 0.0f });
		resting.radius = 0.5f;
		resting.bounce = 0.0f;
		Step(256);
		EXPECT_NEAR(resting.position.y, 2.5f, 0.03f);

		mWorld.Clear(true);
		UseGravity(0.0f);
		const RigidBody& target = AddSphere({ 0.0f, 5.0f, 0.0f });
		Particle& particle = mWorld.GetParticleManager().AddParticle({ -3.0f, 5.0f, 0.0f });
		particle.SetVelocity({ 4.0f * TIME_STEP, 0.0f, 0.0f });
		particle.bounce = 0.0f;
		Step(64);
		EXPECT_NEAR(target.linearVelocity.x, 2.0f, 0.01f); // the same mass, without bounce
		EXPECT_NEAR(particle.position.x - particle.lastPosition.x, 2.0f * TIME_STEP, 0.001f);
	}

	TEST_F(RigidBodyTest, CrowdedBodiesStayFiniteAndAboveTheFloor)
	{
		AddFloor();
		for (int i = 0; i < 40; ++i)
		{
			const Vector3 position{ 0.3f * static_cast<float>(i % 3), 1.0f + (0.4f * static_cast<float>(i)), 0.2f * static_cast<float>(i % 4) };
			if (i % 2 == 0)
			{
				AddBox(position, { 0.5f, 0.4f, 0.6f });
			}
			else
			{
				AddSphere(position, 0.5f);
			}
		}
		Step(640);
		for (const auto& body : mWorld.GetRigidBodies())
		{
			ASSERT_TRUE(std::isfinite(Magnitude(body->position)));
			ASSERT_GT(body->position.y, 0.3f);
			ASSERT_LT(Magnitude(body->linearVelocity), 10.0f);
		}
	}

	// Bodies that fall on boxes of the environment, with each body in a different place of the memory for each seed
	std::vector<RigidBody> SimulateBodiesOnBoxes(unsigned int seed)
	{
		std::mt19937 random(1);
		const auto getRandom = [&random](float min, float max) { return min + ((max - min) * static_cast<float>(random() % 1024) / 1024.0f); };

		PhysicsWorld world;
		world.Initilize({});
		world.AddStaticPlane({ Vector3::YAxis, 0.0f });
		for (int i = 0; i < 20; ++i)
		{
			const float x = getRandom(-8.0f, 8.0f);
			const float z = getRandom(-8.0f, 8.0f);
			world.AddStaticOBB({ Quaternion::Identity, { x, 1.0f, z }, Vector3::One });
		}

		// The bodies take the memory that these leave, which is in another order
		std::vector<std::unique_ptr<RigidBody>> memory(400);
		std::ranges::generate(memory, [] { return std::make_unique<RigidBody>(); });
		std::ranges::shuffle(memory, std::mt19937(seed));
		memory.resize(memory.size() / 2);

		for (int i = 0; i < 150; ++i)
		{
			const float x = getRandom(-8.0f, 8.0f);
			const float y = getRandom(2.5f, 8.0f);
			const float z = getRandom(-8.0f, 8.0f);
			world.AddRigidBody(RigidBody::CreateBox({ Quaternion::Identity, { x, y, z }, Vector3(0.5f) }, 1.0f));
		}
		for (int i = 0; i < 120; ++i)
		{
			world.Update(PhysicsWorld::Settings{}.timeStep);
		}

		std::vector<RigidBody> bodies;
		for (const auto& body : world.GetRigidBodies())
		{
			bodies.push_back(*body);
		}
		return bodies;
	}

	TEST(RigidBodySolverTest, ResultDoesNotDependOnTheMemory)
	{
		const std::vector<RigidBody> expected = SimulateBodiesOnBoxes(0);
		for (unsigned int seed = 1; seed < 4; ++seed)
		{
			const std::vector<RigidBody> bodies = SimulateBodiesOnBoxes(seed);
			ASSERT_EQ(bodies.size(), expected.size());
			for (size_t i = 0; i < bodies.size(); ++i)
			{
				// Equal, and not only close
				ASSERT_EQ(bodies[i].position.x, expected[i].position.x) << "Body " << i << ", seed " << seed;
				ASSERT_EQ(bodies[i].position.y, expected[i].position.y) << "Body " << i << ", seed " << seed;
				ASSERT_EQ(bodies[i].position.z, expected[i].position.z) << "Body " << i << ", seed " << seed;
			}
		}
	}

	TEST_F(RigidBodyTest, BodiesCanBeRemoved)
	{
		RigidBody& bodyA = AddSphere(Vector3::Zero);
		const RigidBody& bodyB = AddSphere({ 5.0f, 0.0f, 0.0f });
		mWorld.RemoveRigidBody(bodyA);
		ASSERT_EQ(mWorld.GetRigidBodies().size(), 1u);
		EXPECT_EQ(mWorld.GetRigidBodies().front().get(), &bodyB);

		mWorld.Clear(true);
		EXPECT_TRUE(mWorld.GetRigidBodies().empty());
	}

	TEST_F(RigidBodyTest, ParticlesSeeTheBodyWhereAnotherParticlePushedIt)
	{
		PhysicsWorld::Settings settings;
		settings.gravity = Vector3::Zero;
		mWorld.Initilize(settings);
		RigidBody& body = mWorld.AddRigidBody(RigidBody::CreateSphere({ Vector3::Zero, 1.0f }, 1.0f));

		// The first particle moves the body to x = 0.5, and only there it touches the second one
		auto& particleManager = mWorld.GetParticleManager();
		Particle& wall = particleManager.AddParticle({ -1.0f, 0.0f, 0.0f });
		wall.radius = 0.5f;
		wall.invMass = 0.0f;
		Particle& particle = particleManager.AddParticle({ 1.7f, 0.0f, 0.0f });
		particle.radius = 0.5f;
		mWorld.Update(settings.timeStep * 1.5f);

		EXPECT_NEAR(body.position.x, 0.5f, 0.001f);
		EXPECT_NEAR(particle.position.x, 2.0f, 0.001f);
	}
}

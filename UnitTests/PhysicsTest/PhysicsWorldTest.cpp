#include <Physics/Inc/Physics.h>
#include <Physics/Inc/Particle.h>
#include <gtest/gtest.h>

using namespace Omega;
using namespace Omega::Physics;

namespace PhysicsTest
{
	// A power of two, so the sums of time steps are exact.
	constexpr float kTimeStep = 1.0f / 64.0f;

	class PhysicsWorldTest : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			PhysicsWorld::Settings settings;
			settings.timeStep = kTimeStep;
			mWorld.Initilize(settings);
		}

		void Step(int count)
		{
			for (int i = 0; i < count; ++i)
			{
				mWorld.Update(kTimeStep);
			}
		}

		std::shared_ptr<Particle> AddParticle(const Math::Vector3& position)
		{
			auto particle = mWorld.GetParticleManager().GetPoolParticle().AcquireObject().lock();
			particle->SetPosition(position);
			return particle;
		}

		PhysicsWorld mWorld;
	};

	TEST_F(PhysicsWorldTest, TestGravity)
	{
		const auto particle = AddParticle({ 1.0f, 10.0f, 2.0f });
		Step(64);

		// Verlet integration from rest: y = y0 + g * dt^2 * n * (n + 1) / 2
		const float expected = 10.0f - 9.8f * kTimeStep * kTimeStep * (64.0f * 65.0f / 2.0f);
		EXPECT_NEAR(particle->position.y, expected, 0.001f);
		EXPECT_FLOAT_EQ(particle->position.x, 1.0f);
		EXPECT_FLOAT_EQ(particle->position.z, 2.0f);
	}

	TEST_F(PhysicsWorldTest, TestStaticPlaneStopsParticle)
	{
		mWorld.AddStaticPlane({ Math::Vector3::YAxis, 0.0f });
		const auto particle = AddParticle({ 0.0f, 1.0f, 0.0f });
		particle->bounce = 0.3f;

		for (int i = 0; i < 64; ++i)
		{
			Step(1);
			ASSERT_GT(particle->position.y, -0.001f) << "step " << i;
		}
	}

	TEST_F(PhysicsWorldTest, TestFixedConstraint)
	{
		const auto particle = AddParticle({ 0.0f, 3.0f, 0.0f });
		mWorld.GetParticleManager().GetConstraints().push_back(std::make_unique<Fixed>(particle.get()));
		Step(10);
		EXPECT_FLOAT_EQ(particle->position.y, 3.0f);
	}

	TEST_F(PhysicsWorldTest, TestSpringConstraint)
	{
		const auto particleA = AddParticle({ 0.0f, 0.0f, 0.0f });
		const auto particleB = AddParticle({ 4.0f, 0.0f, 0.0f });

		Spring(particleA.get(), particleB.get(), 2.0f).Apply();
		EXPECT_FLOAT_EQ(particleA->position.x, 1.0f);
		EXPECT_FLOAT_EQ(particleB->position.x, 3.0f);
	}

	TEST_F(PhysicsWorldTest, OnlyParticlesInUseAreInTheWorld)
	{
		auto& particleManager = mWorld.GetParticleManager();
		EXPECT_TRUE(particleManager.GetAllParticles().empty());

		particleManager.ShotStickParticles();
		EXPECT_EQ(particleManager.GetAllParticles().size(), 2u);

		particleManager.BurstParticles();
		EXPECT_EQ(particleManager.GetAllParticles().size(), particleManager.GetPoolParticle().Size());

		mWorld.Clear();
		EXPECT_TRUE(particleManager.GetAllParticles().empty());
	}

	TEST_F(PhysicsWorldTest, AddedParticlesMoveAndCanBeMoreThanThePool)
	{
		auto& particleManager = mWorld.GetParticleManager();
		const size_t count = particleManager.GetPoolParticle().Size() * 2;
		for (size_t i = 0; i < count; ++i)
		{
			particleManager.AddParticle({ static_cast<float>(i), 10.0f, 0.0f });
		}
		Step(1);

		const auto particles = particleManager.GetAllParticles();
		ASSERT_EQ(particles.size(), count);
		for (size_t i = 0; i < count; ++i)
		{
			EXPECT_FLOAT_EQ(particles[i]->position.x, static_cast<float>(i));
			EXPECT_LT(particles[i]->position.y, 10.0f);
		}

		mWorld.Clear(true);
		EXPECT_TRUE(particleManager.GetAllParticles().empty());
	}

	TEST_F(PhysicsWorldTest, TestDebugDraw)
	{
		mWorld.GetParticleManager().ShotStickParticles();
		mWorld.AddStaticOBB(Math::OBB{});

		Graphics::SimpleDraw::InitializeBuffers();
		mWorld.DebugDraw();
		EXPECT_FALSE(Graphics::SimpleDraw::GetLineVertices().empty());
		EXPECT_TRUE(Graphics::SimpleDraw::GetScreenLineVertices().empty());

		Graphics::SimpleDraw::ClearBuffers();
		EXPECT_TRUE(Graphics::SimpleDraw::GetLineVertices().empty());
		Graphics::SimpleDraw::TerminateBuffers();
	}

	TEST_F(PhysicsWorldTest, SpringSeparatesParticlesAtTheSamePoint)
	{
		const auto particleA = AddParticle({ 1.0f, 2.0f, 3.0f });
		const auto particleB = AddParticle({ 1.0f, 2.0f, 3.0f });

		Spring(particleA.get(), particleB.get(), 2.0f).Apply();
		EXPECT_FLOAT_EQ(Math::Distance(particleA->position, particleB->position), 2.0f);
		EXPECT_FLOAT_EQ((particleA->position + particleB->position).y, 4.0f); // both moved the same
	}

	TEST_F(PhysicsWorldTest, SpringDoesNotMoveParticlesWithInfiniteMass)
	{
		const auto particleA = AddParticle({ 0.0f, 0.0f, 0.0f });
		const auto particleB = AddParticle({ 4.0f, 0.0f, 0.0f });
		const Spring spring(particleA.get(), particleB.get(), 2.0f);

		particleA->invMass = 0.0f;
		particleB->invMass = 0.0f;
		spring.Apply();
		EXPECT_FLOAT_EQ(particleA->position.x, 0.0f);
		EXPECT_FLOAT_EQ(particleB->position.x, 4.0f);

		particleB->invMass = 1.0f;
		spring.Apply();
		EXPECT_FLOAT_EQ(particleA->position.x, 0.0f);
		EXPECT_FLOAT_EQ(particleB->position.x, 2.0f);
	}

	TEST_F(PhysicsWorldTest, SphereRestsOnThePlaneAtItsRadius)
	{
		mWorld.AddStaticPlane({ Math::Vector3::YAxis, 0.0f });
		const auto particle = AddParticle({ 0.0f, 3.0f, 0.0f });
		particle->radius = 1.0f;
		particle->bounce = 0.3f;

		for (int i = 0; i < 640; ++i)
		{
			Step(1);
			ASSERT_GE(particle->position.y, 0.999f) << "step " << i;
		}
		EXPECT_NEAR(particle->position.y, 1.0f, 0.01f);
	}

	TEST_F(PhysicsWorldTest, SphereRestsOnTheBoxAtItsRadius)
	{
		mWorld.AddStaticOBB({ Math::Quaternion::Identity, { 0.0f, 1.0f, 0.0f }, { 5.0f, 0.5f, 5.0f } });
		const auto particle = AddParticle({ 0.0f, 4.0f, 0.0f });
		particle->radius = 1.0f;
		particle->bounce = 0.3f;

		for (int i = 0; i < 640; ++i)
		{
			Step(1);
			ASSERT_GE(particle->position.y, 2.499f) << "step " << i;
		}
		EXPECT_NEAR(particle->position.y, 2.5f, 0.01f);
	}

	TEST_F(PhysicsWorldTest, FastParticleDoesNotCrossAThinBox)
	{
		mWorld.AddStaticOBB({ Math::Quaternion::Identity, Math::Vector3::Zero, { 5.0f, 0.1f, 5.0f } });
		const auto particle = AddParticle({ 0.0f, 1.0f, 0.0f });
		particle->radius = 0.1f;
		particle->SetVelocity({ 0.0f, -2.0f, 0.0f }); // in one step, ten times the height of the box
		Step(1);
		EXPECT_NEAR(particle->position.y, 0.2f, 0.001f);
		EXPECT_GT(particle->position.y, particle->lastPosition.y); // it bounced up
	}

	TEST_F(PhysicsWorldTest, BounceDoesNotAddEnergy)
	{
		mWorld.AddStaticPlane({ Math::Vector3::YAxis, 0.0f });
		const auto particle = AddParticle({ 0.0f, 3.0f, 0.0f });
		particle->radius = 0.5f;
		particle->bounce = 1.0f;

		for (int i = 0; i < 640; ++i)
		{
			Step(1);
			ASSERT_LE(particle->position.y, 3.0f) << "step " << i;
		}
	}
}

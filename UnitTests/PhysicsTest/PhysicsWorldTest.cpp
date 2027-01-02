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

	TEST_F(PhysicsWorldTest, BothListsHaveTheSameParticles)
	{
		auto& particleManager = mWorld.GetParticleManager();
		particleManager.ShotStickParticles();
		particleManager.AddParticle(Math::Vector3::Zero);

		std::vector<Particle*> list{ nullptr }; // what it had before goes away
		particleManager.GetAllParticles(list);
		const auto shared = particleManager.GetAllParticles();
		ASSERT_EQ(list.size(), 3u);
		EXPECT_TRUE(std::ranges::equal(list, shared, {}, {}, [](const auto& particle) { return particle.get(); }));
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

	class ParticleCollisionTest : public PhysicsWorldTest
	{
	protected:
		void SetUp() override
		{
			UseSettings({ 0.0f, 0.0f, 0.0f });
		}

		void UseSettings(const Math::Vector3& gravity, int iterations = 1)
		{
			PhysicsWorld::Settings settings;
			settings.timeStep = kTimeStep;
			settings.gravity = gravity;
			settings.iterations = iterations;
			settings.particleCollision = true;
			mWorld.Initilize(settings);
		}

		std::shared_ptr<Particle> AddMovingParticle(float x, float speed, float invMass)
		{
			const auto particle = AddParticle({ x, 0.0f, 0.0f });
			particle->SetVelocity({ speed, 0.0f, 0.0f });
			particle->invMass = invMass;
			return particle;
		}

		static float GetSpeed(const Particle& particle)
		{
			return particle.position.x - particle.lastPosition.x;
		}
	};

	TEST_F(ParticleCollisionTest, EqualParticlesExchangeVelocities)
	{
		const auto particleA = AddMovingParticle(-2.0f, 0.1f, 1.0f);
		const auto particleB = AddMovingParticle(2.0f, 0.0f, 1.0f);
		Step(40);
		EXPECT_NEAR(GetSpeed(*particleA), 0.0f, 0.0001f);
		EXPECT_NEAR(GetSpeed(*particleB), 0.1f, 0.0001f);
		EXPECT_GE(particleB->position.x - particleA->position.x, 2.0f);
	}

	TEST_F(ParticleCollisionTest, LessBounceKeepsMomentumOfDifferentMasses)
	{
		const auto heavy = AddMovingParticle(-2.0f, 0.1f, 0.25f); // mass 4
		const auto light = AddMovingParticle(2.0f, -0.05f, 1.0f);
		light->bounce = 0.0f;
		Step(40);
		// Without bounce they move together: (4 * 0.1 - 0.05) / 5
		EXPECT_NEAR(GetSpeed(*heavy), 0.07f, 0.0001f);
		EXPECT_NEAR(GetSpeed(*light), 0.07f, 0.0001f);
	}

	TEST_F(ParticleCollisionTest, ParticleWithInfiniteMassDoesNotMove)
	{
		const auto wall = AddMovingParticle(0.0f, 0.0f, 0.0f);
		const auto particle = AddMovingParticle(-3.0f, 0.1f, 1.0f);
		Step(30);
		EXPECT_FLOAT_EQ(wall->position.x, 0.0f);
		EXPECT_NEAR(GetSpeed(*particle), -0.1f, 0.0001f);

		const auto otherWall = AddMovingParticle(0.5f, 0.0f, 0.0f); // overlaps the first one
		Step(1);
		EXPECT_FLOAT_EQ(wall->position.x, 0.0f);
		EXPECT_FLOAT_EQ(otherWall->position.x, 0.5f);
	}

	TEST_F(ParticleCollisionTest, IsOffByDefault)
	{
		PhysicsWorld::Settings settings;
		settings.gravity = Math::Vector3::Zero;
		mWorld.Initilize(settings);
		const auto particleA = AddParticle({ 0.0f, 0.0f, 0.0f });
		const auto particleB = AddParticle({ 0.5f, 0.0f, 0.0f });
		Step(10);
		EXPECT_FLOAT_EQ(particleA->position.x, 0.0f);
		EXPECT_FLOAT_EQ(particleB->position.x, 0.5f);
	}

	TEST_F(ParticleCollisionTest, StackOfParticlesStaysApart)
	{
		UseSettings({ 0.0f, -9.8f, 0.0f }, 8);
		mWorld.AddStaticPlane({ Math::Vector3::YAxis, 0.0f });
		std::vector<std::shared_ptr<Particle>> particles;
		for (int i = 0; i < 3; ++i)
		{
			particles.push_back(AddParticle({ 0.0f, 1.0f + (2.5f * static_cast<float>(i)), 0.0f }));
			particles.back()->bounce = 0.0f;
		}
		Step(640);
		EXPECT_NEAR(particles[0]->position.y, 1.0f, 0.02f);
		EXPECT_NEAR(particles[1]->position.y, 3.0f, 0.04f);
		EXPECT_NEAR(particles[2]->position.y, 5.0f, 0.06f);
	}

	TEST_F(ParticleCollisionTest, CrowdedParticlesSeparateAndStayFinite)
	{
		UseSettings({ 0.0f, 0.0f, 0.0f }, 4);
		auto& particleManager = mWorld.GetParticleManager();
		for (int i = 0; i < 64; ++i)
		{
			Particle& particle = particleManager.AddParticle(
				{ 0.1f * static_cast<float>(i % 4), 0.1f * static_cast<float>((i / 4) % 4), 0.1f * static_cast<float>(i / 16) });
			particle.radius = 0.1f;
			particle.bounce = 0.0f;
		}
		Step(256);

		const auto particles = particleManager.GetAllParticles();
		for (size_t i = 0; i < particles.size(); ++i)
		{
			for (size_t j = i + 1; j < particles.size(); ++j)
			{
				ASSERT_GT(Math::Distance(particles[i]->position, particles[j]->position), 0.19f) << i << " and " << j;
			}
		}
	}

	TEST_F(ParticleCollisionTest, BounceOnParticleDoesNotMoveItToTheOtherSideOfTheBox)
	{
		mWorld.AddStaticOBB({ Math::Quaternion::Identity, Math::Vector3::Zero, { 5.0f, 0.1f, 5.0f } });
		const auto obstacle = AddMovingParticle(0.0f, 0.0f, 0.0f); // in the middle of the box
		obstacle->radius = 0.5f;
		const auto particle = AddParticle({ 0.0f, 1.4f, 0.0f });
		particle->radius = 0.1f;
		particle->SetVelocity({ 0.0f, -1.0f, 0.0f });
		Step(1);
		EXPECT_NEAR(particle->position.y, 0.6f, 0.001f);
	}
}

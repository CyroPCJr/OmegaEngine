#include <AI/Inc/AI.h>
#include <gtest/gtest.h>

using namespace Omega::AI;
using namespace Omega::Math;
using namespace Omega::Graphics;

namespace AITest
{
	class AgentTest : public ::testing::Test
	{
	protected:
		void SetUp() override { mWorld.Initialize({ { 100.0f, 100.0f }, 10.0f }); }

		AIWorld mWorld;
	};

	TEST_F(AgentTest, TestUniqueId)
	{
		const Agent first(mWorld, 7u);
		const Agent second(mWorld, 7u);
		EXPECT_EQ(first.GetTypeId(), 7u);
		EXPECT_NE(first.GetUniqueId(), second.GetUniqueId());
	}

	TEST_F(AgentTest, TestNeighborhood)
	{
		Agent nearby(mWorld, 1u), otherType(mWorld, 2u), distant(mWorld, 1u);
		nearby.position = { 25.0f, 25.0f };
		otherType.position = { 25.0f, 25.0f };
		distant.position = { 95.0f, 95.0f };
		mWorld.Update();

		const AgentList neighbors = mWorld.GetNeighborhood({ { 20.0f, 20.0f }, 10.0f }, 1u);
		ASSERT_EQ(neighbors.size(), 1u);
		EXPECT_EQ(neighbors.front(), &nearby);
	}

	TEST_F(AgentTest, TestLineOfSight)
	{
		mWorld.AddWalls({ { 50.0f, 0.0f }, { 50.0f, 50.0f } });
		EXPECT_FALSE(mWorld.HasLineOfSight({ 10.0f, 25.0f }, { 90.0f, 25.0f }));
		EXPECT_TRUE(mWorld.HasLineOfSight({ 10.0f, 75.0f }, { 90.0f, 75.0f }));
	}

	TEST_F(AgentTest, TestSteering)
	{
		Agent agent(mWorld, 1u);
		agent.position = { 10.0f, 10.0f };
		agent.destination = { 50.0f, 10.0f };
		agent.maxSpeed = 5.0f;

		SteeringModule steering(agent);
		auto seek = steering.AddBehavior<SeekBehaviour>("Seek");
		EXPECT_FLOAT_EQ(steering.Calculate().x, 0.0f);

		seek->SetActive(true);
		const Vector2 force = steering.Calculate();
		EXPECT_FLOAT_EQ(force.x, 5.0f);
		EXPECT_FLOAT_EQ(force.y, 0.0f);

		SimpleDraw::InitializeBuffers();
		steering.ShowDebugDraw();
		EXPECT_FALSE(SimpleDraw::GetScreenLineVertices().empty());
		SimpleDraw::TerminateBuffers();
	}

	TEST_F(AgentTest, ArriveSlowsDownUntilItStops)
	{
		Agent agent(mWorld, 1u);
		agent.position = { 10.0f, 10.0f };
		agent.destination = { 50.0f, 10.0f };
		agent.maxSpeed = 20.0f;
		ArriveBehaviour arrive;
		arrive.SetSlowRadius(10.0f);

		float maxSpeed = 0.0f;
		constexpr float deltaTime = 1.0f / 60.0f;
		for (int i = 0; i < 600; ++i)
		{
			agent.velocity = Truncate(agent.velocity + (arrive.Calculate(agent) * deltaTime), agent.maxSpeed);
			agent.position += agent.velocity * deltaTime;
			maxSpeed = std::max(maxSpeed, Magnitude(agent.velocity));
			ASSERT_LT(agent.position.x, 51.0f) << "step " << i;
		}
		EXPECT_GT(maxSpeed, 10.0f);
		EXPECT_NEAR(agent.position.x, 50.0f, 0.1f);
		EXPECT_NEAR(Magnitude(agent.velocity), 0.0f, 0.1f);
	}

	TEST_F(AgentTest, ArriveSpeedFollowsTheDistance)
	{
		Agent agent(mWorld, 1u);
		agent.destination = { 5.0f, 0.0f }; // at half of the slow radius
		agent.maxSpeed = 20.0f;
		agent.velocity = { 10.0f, 0.0f };
		ArriveBehaviour arrive;
		arrive.SetSlowRadius(10.0f);
		EXPECT_NEAR(Magnitude(arrive.Calculate(agent)), 0.0f, 0.001f);
	}

	TEST_F(AgentTest, ArriveStaysAtTheDestination)
	{
		Agent agent(mWorld, 1u);
		agent.position = agent.destination = { 50.0f, 10.0f };
		ArriveBehaviour arrive;
		EXPECT_EQ(Magnitude(arrive.Calculate(agent)), 0.0f);

		agent.velocity = { 1.0f, 0.0f };
		const Vector2 force = arrive.Calculate(agent);
		EXPECT_LT(force.x, 0.0f);
		EXPECT_TRUE(std::isfinite(force.x));
	}

	struct Light
	{
		int changes = 0;
	};

	class LightOn : public State<Light>
	{
	public:
		void Enter(Light& light) override { ++light.changes; }
		void Update(Light&, float) override {}
		void Exit(Light&) override {}
	};

	class LightOff : public State<Light>
	{
	public:
		void Enter(Light&) override {}
		void Update(Light&, float) override {}
		void Exit(Light& light) override { ++light.changes; }
	};

	TEST(StateMachineTest, TestChangeState)
	{
		Light light;
		StateMachine<Light> stateMachine(light);
		stateMachine.AddState<LightOff>("Off");
		stateMachine.AddState<LightOn>("On");
		stateMachine.ChangeState("On");
		EXPECT_EQ(light.changes, 2);
	}

	TEST(AIWorldTest, FindsNeighborsNearTheEdges)
	{
		AIWorld world;
		world.Initialize({ { 200.0f, 200.0f }, 100.0f });
		Agent topLeft(world, 1);
		Agent bottomRight(world, 1);
		topLeft.position = { 10.0f, 10.0f };
		bottomRight.position = { 200.0f, 200.0f }; // the end of the last cell
		world.Update();

		EXPECT_EQ(world.GetNeighborhood({ { 20.0f, 20.0f }, 50.0f }, 1), AgentList{ &topLeft });
		EXPECT_EQ(world.GetNeighborhood({ { 190.0f, 190.0f }, 50.0f }, 1), AgentList{ &bottomRight });
	}

	TEST(AIWorldTest, WrapAroundKeepsTheFraction)
	{
		AIWorld world;
		world.Initialize({ { 200.0f, 100.0f }, 100.0f });

		Vector2 position{ 10.25f, 99.75f };
		world.WrapAround(position);
		EXPECT_FLOAT_EQ(position.x, 10.25f);
		EXPECT_FLOAT_EQ(position.y, 99.75f);

		position = { -0.5f, 100.5f };
		world.WrapAround(position);
		EXPECT_FLOAT_EQ(position.x, 199.5f);
		EXPECT_FLOAT_EQ(position.y, 0.5f);

		position = { 200.0f, -1e-9f };
		world.WrapAround(position);
		EXPECT_EQ(position.x, 0.0f);
		EXPECT_LT(position.y, 100.0f);
	}
}

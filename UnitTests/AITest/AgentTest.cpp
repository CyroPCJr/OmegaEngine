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
}

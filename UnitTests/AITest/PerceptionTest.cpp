#include <AI/Inc/AI.h>
#include <gtest/gtest.h>

using namespace Omega::AI;
using namespace Omega::Math;

namespace AITest
{
	TEST(MemoryRecordTest, FindsTheRecordItCreated)
	{
		MemoryRecords records;
		FindOrCreate(records, 7u).importance = 2.0f;
		EXPECT_EQ(FindOrCreate(records, 7u).importance, 2.0f);
		EXPECT_EQ(records.size(), 1u);

		// The type of an agent is in the high bits of its id
		constexpr uint64_t otherType = (uint64_t{ 1 } << 32u) | 7u;
		EXPECT_EQ(FindOrCreate(records, otherType).uniqueId, otherType);
		EXPECT_EQ(records.size(), 2u);
	}

	TEST(PerceptionModuleTest, KeepsOneRecordForEachAgent)
	{
		AIWorld world;
		world.Initialize({ { 100.0f, 100.0f }, 100.0f });
		Agent observer(world, 1u), first(world, 1u), second(world, 1u);
		observer.position = { 50.0f, 10.0f }; // it looks along the y axis
		first.position = { 50.0f, 30.0f };
		second.position = { 50.0f, 50.0f };
		world.Update();

		PerceptionModule perception(observer, [](const Agent&, MemoryRecord&) {});
		perception.SetMemorySpan(1000.0f);
		perception.AddSensor<VisualSensor>("Eyes");
		perception.Update(0.1f);
		first.position = { 50.0f, 40.0f };
		perception.Update(0.1f);

		MemoryRecords records = perception.GetMemoryRecords();
		ASSERT_EQ(records.size(), 2u);
		const auto lastSeen = [&records](const Agent& agent) { return std::get<Vector2>(FindOrCreate(records, agent.GetUniqueId()).properties.at("lastSeenPosition")); };
		EXPECT_FLOAT_EQ(lastSeen(first).y, 40.0f);
		EXPECT_FLOAT_EQ(lastSeen(second).y, 50.0f);
	}

	class VisualSensorTest : public ::testing::Test
	{
	protected:
		VisualSensorTest()
		{
			mWorld.Initialize({ { 200.0f, 200.0f }, 10.0f });
			mObserver.emplace(mWorld, 1u);
			mObserver->position = { 100.0f, 100.0f }; // it looks along the y axis
			mSensor.viewRange = 50.0f;
		}

		// If the sensor sees another agent at this angle from where it looks
		bool Sees(float degrees, float distance, uint32_t typeId = 1u)
		{
			Agent other(mWorld, typeId);
			const float angle = degrees * Constants::DegToRad;
			other.position = mObserver->position + (Vector2(std::sin(angle), std::cos(angle)) * distance);
			mWorld.Update();
			MemoryRecords records;
			mSensor.Update(*mObserver, records, 0.1f);
			return std::ranges::any_of(records, [&other](const MemoryRecord& record) { return record.uniqueId == other.GetUniqueId(); });
		}

		AIWorld mWorld;
		std::optional<Agent> mObserver;
		VisualSensor mSensor;
	};

	TEST_F(VisualSensorTest, AngleIsInDegrees)
	{
		EXPECT_TRUE(Sees(40.0f, 8.0f));
		EXPECT_TRUE(Sees(-40.0f, 8.0f));
		EXPECT_FALSE(Sees(50.0f, 8.0f));
		mSensor.viewAngle = 60.0f;
		EXPECT_TRUE(Sees(50.0f, 8.0f));
	}

	TEST_F(VisualSensorTest, SeesUntilTheViewRange)
	{
		EXPECT_TRUE(Sees(0.0f, 49.0f));
		EXPECT_FALSE(Sees(0.0f, 51.0f));
	}

	TEST_F(VisualSensorTest, SeesTheTypeOfTheTarget)
	{
		EXPECT_FALSE(Sees(0.0f, 8.0f, 2u));
		mSensor.targetType = 2u;
		EXPECT_TRUE(Sees(0.0f, 8.0f, 2u));
		EXPECT_FALSE(Sees(0.0f, 8.0f));
	}

	TEST_F(VisualSensorTest, DoesNotSeeItself)
	{
		mSensor.viewAngle = 180.0f;
		mWorld.Update();
		MemoryRecords records;
		mSensor.Update(*mObserver, records, 0.1f);
		EXPECT_TRUE(records.empty());
	}
}

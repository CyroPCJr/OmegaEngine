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
}

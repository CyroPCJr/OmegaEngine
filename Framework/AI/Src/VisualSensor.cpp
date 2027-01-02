#include "Precompiled.h"
#include "VisualSensor.h"

#include "MemoryRecord.h"
#include "Agent.h"
#include "AIWorld.h"

using namespace Omega::AI;
using namespace Omega::Core;

void VisualSensor::Update(Agent& agent, MemoryRecords& memory, [[maybe_unused]] float deltaTime)
{
	const auto neighbors = agent.world.GetNeighborhood({ agent.position, viewRange }, targetType.value_or(agent.GetTypeId()));
	const float minCosine = std::cos(viewAngle * Math::Constants::DegToRad);
	for (const auto& neighbor : neighbors)
	{
		if (neighbor == &agent)
		{
			continue;
		}

		if (Math::Distance(neighbor->position, agent.position) > viewRange)
		{
			continue;
		}

		if (Math::Dot(Math::Normalize(neighbor->position - agent.position), agent.heading) < minCosine)
		{
			continue;
		}

		if (!agent.world.HasLineOfSight(agent.position, neighbor->position))
		{
			continue;
		}

		MemoryRecord& record = FindOrCreate(memory, neighbor->GetUniqueId());
		record.properties["lastSeenPosition"/*Any property to save specific*/] = neighbor->position; // Save vector2 for wher the entity was
		record.lastRecordedTime = TimeUtil::GetTime();
	}
}

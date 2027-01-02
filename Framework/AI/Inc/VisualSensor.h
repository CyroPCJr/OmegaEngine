#pragma once

#include "Sensor.h"

namespace Omega::AI
{

	class Agent;

	class VisualSensor : public Sensor
	{
	public:
		void Update(Agent& agent, MemoryRecords& memory, [[maybe_unused]] float deltaTime) override;

		float viewRange = 100.0f;
		float viewAngle = 45.0f; // in degrees, from where the agent looks to each side
		std::optional<uint32_t> targetType; // the type of the agents that it sees. Empty for the type of its own agent.
	};

}
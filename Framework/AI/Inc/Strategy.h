#pragma once

#include "Goal.h"

namespace Omega::AI
{
	template <class AgentType>
	class Strategy
	{
	public:
		virtual ~Strategy() = default;

		virtual float CalculateDesirability(AgentType& agent) const = 0;
		virtual std::unique_ptr<Goal<AgentType>> CreateGoal(AgentType& agent) const = 0;
	};
}
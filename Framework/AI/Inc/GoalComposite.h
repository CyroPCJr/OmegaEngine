#pragma once

#include "Goal.h"

namespace Omega::AI
{
	template <class AgentType>
	class GoalComposite : public Goal<AgentType>
	{
	public:
		using Status = Goal<AgentType>::Status;

		GoalComposite(AgentType& agent) noexcept
			: Goal<AgentType>(agent)
		{}

		virtual ~GoalComposite()
		{
			RemoveAllSubgoals();
		}

	protected:
		// The new subgoal goes to the front, so it is processed first.
		// The arguments go to its constructor, after the agent.
		template <class GoalType, class... Args>
		void AddSubgoal(Args&&... args)
		{
			static_assert(std::is_base_of_v<Goal<AgentType>, GoalType>, "[GoalComposite] Can only add goals for AgentType.");
			mSubgoals.push_front(std::make_unique<GoalType>(this->mAgent, std::forward<Args>(args)...));
		}

		void RemoveAllSubgoals()
		{
			for (auto& goal : mSubgoals)
				goal->Terminate();
			mSubgoals.clear();
		}

		Status ProcessSubgoals()
		{
			// Remove all completed goals
			while (!mSubgoals.empty())
			{
				auto& goal = mSubgoals.front();
				if (goal->GetStatus() != Status::Completed && goal->GetStatus() != Status::Failed)
					break;

				goal->Terminate();
				mSubgoals.pop_front();
			}

			// If any Goals remain, continue to process
			if (!mSubgoals.empty())
			{
				Status status = mSubgoals.front()->Process();
				if (status == Status::Completed && mSubgoals.size() > 1)
					return Status::Active;
				else
					return status;
			}
			return Status::Completed;
		}

		std::list<std::unique_ptr<Goal<AgentType>>> mSubgoals;
	};
}
#include <AI/Inc/AI.h>
#include <gtest/gtest.h>

using namespace Omega::AI;

namespace AITest
{
	struct Worker
	{
		float hunger = 0.0f;
		float tiredness = 0.0f;
		std::vector<std::string> log;
	};

	// Logs what happens to it, and finishes after some calls to Process
	class Task : public Goal<Worker>
	{
	public:
		Task(Worker& worker, std::string name, int steps, Status result = Status::Completed)
			: Goal(worker), mName(std::move(name)), mSteps(steps), mResult(result)
		{}

		Status Process() override
		{
			ActivateIfInactive();
			if (--mSteps <= 0)
			{
				mStatus = mResult;
			}
			return mStatus;
		}

		void Terminate() override { mAgent.log.push_back(mName + " end"); }

	protected:
		void Activate() override
		{
			mStatus = Status::Active;
			mAgent.log.push_back(mName + " start");
		}

	private:
		std::string mName;
		int mSteps = 0;
		Status mResult;
	};

	class CookAndEat : public GoalComposite<Worker>
	{
	public:
		CookAndEat(Worker& worker, Status cookResult = Status::Completed)
			: GoalComposite(worker), mCookResult(cookResult)
		{}

		Status Process() override
		{
			ActivateIfInactive();
			return mStatus = ProcessSubgoals();
		}

		void Terminate() override { RemoveAllSubgoals(); }

	protected:
		void Activate() override
		{
			mStatus = Status::Active;
			AddSubgoal<Task>("eat", 1);
			AddSubgoal<Task>("cook", 2, mCookResult);
		}

	private:
		Status mCookResult;
	};

	class EatStrategy : public Strategy<Worker>
	{
	public:
		float CalculateDesirability(Worker& worker) const override { return worker.hunger; }
		std::unique_ptr<Goal<Worker>> CreateGoal(Worker& worker) const override { return std::make_unique<Task>(worker, "eat", 100); }
	};

	class SleepStrategy : public Strategy<Worker>
	{
	public:
		float CalculateDesirability(Worker& worker) const override { return worker.tiredness; }
		std::unique_ptr<Goal<Worker>> CreateGoal(Worker& worker) const override { return std::make_unique<Task>(worker, "sleep", 100); }
	};

	using Log = std::vector<std::string>;

	TEST(GoalCompositeTest, ProcessesTheSubgoalsInOrder)
	{
		Worker worker;
		CookAndEat goal(worker);
		EXPECT_EQ(goal.GetStatus(), CookAndEat::Status::Inactive);
		EXPECT_EQ(goal.Process(), CookAndEat::Status::Active);
		EXPECT_EQ(goal.Process(), CookAndEat::Status::Active); // cooked, but still has to eat
		EXPECT_EQ(goal.Process(), CookAndEat::Status::Completed);
		EXPECT_EQ(worker.log, (Log{ "cook start", "cook end", "eat start" }));
	}

	TEST(GoalCompositeTest, ReportsASubgoalThatFails)
	{
		Worker worker;
		CookAndEat goal(worker, CookAndEat::Status::Failed);
		EXPECT_EQ(goal.Process(), CookAndEat::Status::Active);
		EXPECT_EQ(goal.Process(), CookAndEat::Status::Failed);
	}

	TEST(GoalCompositeTest, TerminatesTheSubgoalsWhenItIsDestroyed)
	{
		Worker worker;
		{
			CookAndEat goal(worker);
			goal.Process();
		}
		EXPECT_EQ(worker.log, (Log{ "cook start", "cook end", "eat end" }));
	}

	TEST(DecisionModuleTest, FollowsTheMostDesirableStrategy)
	{
		Worker worker;
		DecisionModule<Worker> decisions(worker);
		decisions.AddStrategy<EatStrategy>();
		decisions.AddStrategy<SleepStrategy>();

		worker.hunger = 1.0f;
		decisions.Update();
		decisions.Update(); // the same strategy keeps its goal
		EXPECT_EQ(worker.log, (Log{ "eat start" }));

		worker.tiredness = 2.0f;
		decisions.Update();
		EXPECT_EQ(worker.log, (Log{ "eat start", "eat end", "sleep start" }));
	}

	TEST(DecisionModuleTest, StopsWhenNothingIsDesirable)
	{
		Worker worker;
		DecisionModule<Worker> decisions(worker);
		decisions.Update(); // no strategies yet
		decisions.AddStrategy<EatStrategy>();

		worker.hunger = 1.0f;
		decisions.Update();
		worker.hunger = 0.0f;
		decisions.Update();
		decisions.Update();
		EXPECT_EQ(worker.log, (Log{ "eat start", "eat end" }));

		worker.hunger = 1.0f;
		decisions.Update();
		EXPECT_EQ(worker.log, (Log{ "eat start", "eat end", "eat start" }));
	}
}

#include "pch.h"
#include <gtest/gtest.h>
#include <Core/Inc/Core.h>

#include <set>
#include <thread>

using namespace Omega::Core;

namespace CoreTest
{
	TEST(JobSystemTest, VisitsEachItemOnce)
	{
		for (const uint32_t threadCount : { 1u, 2u, 4u, 9u })
		{
			JobSystem jobSystem(threadCount);
			ASSERT_EQ(jobSystem.GetThreadCount(), threadCount);
			for (const size_t count : { 0u, 1u, 2u, 7u, 64u, 1001u })
			{
				for (const size_t partSize : { 1u, 3u, 64u, 5000u })
				{
					std::vector<int> visits(count); // not atomic, because each item belongs to one thread
					jobSystem.ParallelFor(count, partSize, [&](size_t begin, size_t end)
					{
						for (size_t i = begin; i < end; ++i)
						{
							++visits[i];
						}
					});
					ASSERT_EQ(std::ranges::count(visits, 1), static_cast<std::ptrdiff_t>(count))
						<< threadCount << " threads, " << count << " items, parts of " << partSize;
				}
			}
		}
	}

	TEST(JobSystemTest, PartsAreNotLargerThanAsked)
	{
		JobSystem jobSystem(4);
		std::atomic<bool> isLarger = false;
		jobSystem.ParallelFor(100, 7, [&](size_t begin, size_t end)
		{
			if (end <= begin || end - begin > 7) isLarger = true;
		});
		ASSERT_FALSE(isLarger);
	}

	TEST(JobSystemTest, SharesTheWorkBetweenTheThreads)
	{
		JobSystem jobSystem(2);
		std::atomic<int> arrived = 0;
		// Each part waits for the other one, so this only ends if two threads run them at the same time
		jobSystem.ParallelFor(2, 1, [&](size_t, size_t)
		{
			++arrived;
			while (arrived < 2)
			{
				std::this_thread::yield();
			}
		});
		ASSERT_EQ(arrived, 2);
	}

	TEST(JobSystemTest, WithOneThreadEverythingRunsOnTheCaller)
	{
		JobSystem jobSystem(1);
		std::set<std::thread::id> threads;
		jobSystem.ParallelFor(100, 1, [&](size_t, size_t) { threads.insert(std::this_thread::get_id()); });
		ASSERT_EQ(threads, std::set{ std::this_thread::get_id() });
	}

	TEST(JobSystemTest, ParallelForInsideOfAnotherOneWorks)
	{
		JobSystem jobSystem(4);
		std::vector<std::vector<int>> visits(20, std::vector<int>(50));
		jobSystem.ParallelFor(visits.size(), 1, [&](size_t outerBegin, size_t outerEnd)
		{
			for (size_t i = outerBegin; i < outerEnd; ++i)
			{
				jobSystem.ParallelFor(visits[i].size(), 8, [&, i](size_t begin, size_t end)
				{
					for (size_t j = begin; j < end; ++j)
					{
						++visits[i][j];
					}
				});
			}
		});
		for (const auto& row : visits)
		{
			ASSERT_EQ(std::ranges::count(row, 1), 50);
		}
	}

	TEST(JobSystemTest, EachJobSeesTheResultsOfTheLastOne)
	{
		JobSystem jobSystem(4);
		std::vector<int> values(64);
		std::vector<int> lastValues(64);
		for (int i = 0; i < 2000; ++i)
		{
			values.swap(lastValues);
			jobSystem.ParallelFor(values.size(), 8, [&](size_t begin, size_t end)
			{
				for (size_t j = begin; j < end; ++j)
				{
					values[j] = lastValues[values.size() - 1 - j] + 1; // usually written by another thread
				}
			});
		}
		ASSERT_EQ(std::ranges::count(values, 2000), 64);
	}

	TEST(JobSystemTest, WorksWithoutTheSystem)
	{
		ASSERT_EQ(JobSystem::Get(), nullptr);
		size_t total = 0;
		ParallelFor(10, 2, [&](size_t begin, size_t end) { total += end - begin; });
		ASSERT_EQ(total, 10u);

		JobSystem::StaticInitialize(3);
		ASSERT_EQ(JobSystem::Get()->GetThreadCount(), 3u);
		std::atomic<size_t> sharedTotal = 0;
		ParallelFor(10, 2, [&](size_t begin, size_t end) { sharedTotal += end - begin; });
		JobSystem::StaticTerminate();
		ASSERT_EQ(sharedTotal, 10u);
		ASSERT_EQ(JobSystem::Get(), nullptr);
	}

	TEST(JobSystemTest, ManyThreadsCanWriteToTheLog)
	{
		std::vector<std::string> messages; // the handler does not need a lock
		const EventHandlerId id = OnDebugLog += [&messages](const std::string& message) { messages.push_back(message); };
		JobSystem jobSystem(4);
		jobSystem.ParallelFor(100, 1, [](size_t begin, size_t) { DebugLog("Part %zu\n", begin); });
		OnDebugLog -= id;

		ASSERT_EQ(messages.size(), 100u);
		std::ranges::sort(messages);
		ASSERT_EQ(std::ranges::adjacent_find(messages), messages.end());
	}
}

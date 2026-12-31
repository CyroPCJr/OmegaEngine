#include <AI/Inc/AI.h>
#include <gtest/gtest.h>

using namespace Omega::AI;

namespace AITest
{
	// 5x5 grid with a wall on column 2 that is only open on the last row
	class PathfindingTest : public ::testing::Test
	{
	protected:
		void SetUp() override { mGraph.Resize(5, 5); }

		static bool IsBlocked(Coord coord) { return coord.x == 2 && coord.y < 4; }

		static float GetCost(Coord from, Coord to)
		{
			return (from.x != to.x && from.y != to.y) ? 1.414f : 1.0f;
		}

		static void ExpectValidPath(const Path& path)
		{
			ASSERT_FALSE(path.empty());
			EXPECT_TRUE(path.front() == kStart);
			EXPECT_TRUE(path.back() == kEnd);
			for (size_t i = 0; i < path.size(); ++i)
			{
				EXPECT_FALSE(IsBlocked(path[i]));
				if (i > 0)
				{
					const Coord step = path[i] - path[i - 1];
					EXPECT_LE(std::abs(step.x), 1);
					EXPECT_LE(std::abs(step.y), 1);
				}
			}
		}

		static float PathCost(const Path& path)
		{
			float cost = 0.0f;
			for (size_t i = 1; i < path.size(); ++i)
			{
				cost += GetCost(path[i - 1], path[i]);
			}
			return cost;
		}

		static constexpr Coord kStart{ 0, 0 };
		static constexpr Coord kEnd{ 4, 0 };
		// Four diagonal and four straight steps through (2, 4)
		static constexpr float kShortestCost = 4.0f * 1.414f + 4.0f;

		Graph mGraph;
	};

	TEST_F(PathfindingTest, TestBFS)
	{
		const Path path = BFS().Search(mGraph, kStart, kEnd, IsBlocked);
		ExpectValidPath(path);
		EXPECT_EQ(path.size(), 9u);
	}

	TEST_F(PathfindingTest, TestDFS)
	{
		ExpectValidPath(DFS().Search(mGraph, kStart, kEnd, IsBlocked));
	}

	TEST_F(PathfindingTest, TestDijkstra)
	{
		const Path path = Dijkstras().Search(mGraph, kStart, kEnd, IsBlocked, GetCost);
		ExpectValidPath(path);
		EXPECT_NEAR(PathCost(path), kShortestCost, 0.001f);
	}

	TEST_F(PathfindingTest, TestAStar)
	{
		AStar search;
		const auto heuristic = [&search](Coord from, Coord to) { return search.EstimateCoord(from, to); };
		const Path path = search.Search(mGraph, kStart, kEnd, IsBlocked, GetCost, heuristic);
		ExpectValidPath(path);
		EXPECT_NEAR(PathCost(path), kShortestCost, 0.001f);
	}

	TEST_F(PathfindingTest, TestNoPath)
	{
		const auto isWall = [](Coord coord) { return coord.x == 2; };
		EXPECT_TRUE(BFS().Search(mGraph, kStart, kEnd, isWall).empty());
	}

	TEST_F(PathfindingTest, ResizeDoesNotRepeatNeighbors)
	{
		mGraph.Resize(5, 5);
		EXPECT_EQ(mGraph.GetNode({ 0, 0 })->neighbors.size(), 3u);
		EXPECT_EQ(mGraph.GetNode({ 2, 2 })->neighbors.size(), 8u);

		// A smaller graph does not keep neighbors that no longer exist
		mGraph.Resize(2, 2);
		EXPECT_EQ(mGraph.GetNode({ 1, 1 })->neighbors.size(), 3u);
	}

	TEST(AStarTest, ChebyshevIsTheLargestDistanceOfAnAxis)
	{
		AStar search;
		EXPECT_FLOAT_EQ(search.EstimateCoord({ 0, 0 }, { 5, 3 }, HeuristicType::Chebyshev), 5.0f);
		EXPECT_FLOAT_EQ(search.EstimateCoord({ 5, 3 }, { 0, 0 }, HeuristicType::Chebyshev), 5.0f);
		EXPECT_FLOAT_EQ(search.EstimateCoord({ 1, 0 }, { 0, 4 }, HeuristicType::Chebyshev), 4.0f);
	}
}

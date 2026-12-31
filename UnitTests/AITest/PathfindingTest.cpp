#include <AI/Inc/AI.h>
#include <gtest/gtest.h>

#include <limits>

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

	TEST_F(PathfindingTest, DijkstraClosesEachNodeOnce)
	{
		Dijkstras search;
		// The end is closed, so the search visits all the other nodes
		const auto isBlocked = [](Coord coord) { return coord == kEnd; };
		EXPECT_TRUE(search.Search(mGraph, kStart, kEnd, isBlocked, GetCost).empty());
		EXPECT_EQ(search.GetClosedList().size(), 24u);
	}

	TEST(OpenListTest, CheapestFirstAndThenTheOldest)
	{
		OpenList list;
		list.Push({ 0, 0 }, 3.0f);
		list.Push({ 1, 0 }, 1.0f);
		list.Push({ 2, 0 }, 3.0f);
		list.Push({ 3, 0 }, 1.0f);
		list.Push({ 4, 0 }, 2.0f);

		for (const int expected : { 1, 3, 4, 0, 2 })
		{
			ASSERT_FALSE(list.IsEmpty());
			EXPECT_EQ(list.Pop().x, expected);
		}
		EXPECT_TRUE(list.IsEmpty());
	}

	// The cost of each cell changes, so many nodes get a cheaper way after they are in the open list
	TEST(LargeMapTest, AStarAndDijkstraFindTheShortestPath)
	{
		constexpr int size = 60;
		constexpr Coord start{ 0, 0 };
		constexpr Coord end{ size - 1, size - 1 };
		const auto isBlocked = [](Coord coord) { return coord.x % 10 == 5 && coord.y % 7 != 3; };
		const auto getCost = [](Coord, Coord to) { return static_cast<float>(1 + (to.x * 7 + to.y * 13) % 9); };

		Graph graph;
		graph.Resize(size, size);

		// The expected cost comes from a simple method: repeat until no cell gets cheaper
		std::vector<float> costs(size * size, std::numeric_limits<float>::max());
		costs[graph.GetIndex(start)] = 0.0f;
		for (bool changed = true; changed;)
		{
			changed = false;
			for (int i = 0; i < size * size; ++i)
			{
				const Coord from{ i % size, i / size };
				if (costs[i] == std::numeric_limits<float>::max())
				{
					continue;
				}
				for (const Coord& to : graph.GetNode(from)->neighbors)
				{
					const float cost = costs[i] + getCost(from, to);
					if (!isBlocked(to) && cost < costs[graph.GetIndex(to)])
					{
						costs[graph.GetIndex(to)] = cost;
						changed = true;
					}
				}
			}
		}
		const float expectedCost = costs[graph.GetIndex(end)];

		const auto getPathCost = [&](const Path& path)
		{
			float cost = 0.0f;
			for (size_t i = 1; i < path.size(); ++i)
			{
				cost += getCost(path[i - 1], path[i]);
			}
			return cost;
		};

		const Path dijkstra = Dijkstras().Search(graph, start, end, isBlocked, getCost);
		ASSERT_FALSE(dijkstra.empty());
		EXPECT_EQ(getPathCost(dijkstra), expectedCost); // whole numbers, so the sums are exact

		AStar search;
		// Each step costs at least 1, so this never estimates too much
		const auto getHeuristic = [&search](Coord from, Coord to) { return search.EstimateCoord(from, to, HeuristicType::Chebyshev); };
		const Path aStar = search.Search(graph, start, end, isBlocked, getCost, getHeuristic);
		ASSERT_FALSE(aStar.empty());
		EXPECT_EQ(getPathCost(aStar), expectedCost);
	}

	TEST(AStarTest, ChebyshevIsTheLargestDistanceOfAnAxis)
	{
		AStar search;
		EXPECT_FLOAT_EQ(search.EstimateCoord({ 0, 0 }, { 5, 3 }, HeuristicType::Chebyshev), 5.0f);
		EXPECT_FLOAT_EQ(search.EstimateCoord({ 5, 3 }, { 0, 0 }, HeuristicType::Chebyshev), 5.0f);
		EXPECT_FLOAT_EQ(search.EstimateCoord({ 1, 0 }, { 0, 4 }, HeuristicType::Chebyshev), 4.0f);
	}
}

#include "Precompiled.h"
#include "AStar.h"
#include <algorithm>

using namespace Omega::AI;

void AStar::Reset(const Graph& graph)
{
	openList.Clear();
	closedList.clear();
	h.clear();
	g.clear();
	parent.clear();
	opened.clear();
	closed.clear();

	const int totalResize = graph.GetColumns() * graph.GetRows();
	parent.resize(totalResize);
	h.resize(totalResize, 0.0f);
	g.resize(totalResize, 0.0f);
	opened.resize(totalResize);
	closed.resize(totalResize);
}

Path AStar::Search(const Graph& graph,
	const Coord& start,
	const Coord& end,
	std::function<bool(Coord)> isBlocked,
	std::function<float(Coord, Coord)> getCost,
	std::function<float(Coord, Coord)> getHeuristic)
{
	Reset(graph);

	//-  Add start to the open list;
	const int startIndex = graph.GetIndex(start);
	opened[startIndex] = true;
	h[startIndex] = getHeuristic(start, end);
	openList.Push(start, h[startIndex]);

	//- Keep searching until we are done;
	bool found = false;
	while (!found && !openList.IsEmpty())
	{
		//- Pick the next node from the open list;
		const Coord current = openList.Pop();
		const int currentIndex = graph.GetIndex(current);
		if (closed[currentIndex])
		{
			continue; // an old entry of a node that got cheaper
		}

		//- If node is end, we are done;
		if (current == end)
		{
			found = true;
		}
		else
		{
			//- else , expand node;
			auto currentNode = graph.GetNode(current);
			if (currentNode)
			{
				for (auto& neighbor : currentNode->neighbors)
				{
					// if the neightbor is blocked, skip it
					int neighborIndex = graph.GetIndex(neighbor);
					if (isBlocked(neighbor) || closed[neighborIndex])
					{
						continue;
					}

					const float cost = g[currentIndex] + getCost(current, neighbor);
					if (!opened[neighborIndex])
					{
						opened[neighborIndex] = true;
						// how much the rest of the way!
						h[neighborIndex] = getHeuristic(neighbor, end);
					}
					else if (cost >= g[neighborIndex])
					{
						continue;
					}

					// A new node, or a cheaper way to a known one (edge relaxation)
					parent[neighborIndex] = current;
					g[neighborIndex] = cost;
					openList.Push(neighbor, cost + h[neighborIndex]);
				}
			}

		}
		//- close node;
		closedList.push_back(current);
		closed[currentIndex] = true;
	}

	Path path;
	if (found)
	{
		std::list<Coord> trace;
		Coord next = end;
		while (next.isValid())
		{
			trace.push_front(next);
			next = parent[graph.GetIndex(next)];
		}

		path.reserve(trace.size());
		for (auto& node : trace)
		{
			path.push_back(node);
		}
	}

	return path;
}

float AStar::EstimateCoord(const Coord& begin, const Coord& dest, const HeuristicType& heuristic)
{
	const Coord& dCoord = begin - dest;
	float distance = 0.0f;
	float x = static_cast<float>(dCoord.x);
	float y = static_cast<float>(dCoord.y);

	switch (heuristic)
	{
	case HeuristicType::Euclidian:
	{
		distance = sqrtf(x * x + y * y);
	}
	break;
	case HeuristicType::Manhattan:
	{
		distance = fabsf(x) + fabsf(y);
	}
	break;
	case HeuristicType::Chebyshev:
	{
		distance = std::fmax(fabsf(x), fabsf(y));
	}
	break;
	default:
		break;
	}
	return distance;
}

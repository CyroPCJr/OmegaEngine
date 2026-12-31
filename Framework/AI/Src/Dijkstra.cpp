#include "Precompiled.h"
#include "Dijkstras.h"

using namespace Omega::AI;

void Dijkstras::Reset(const Graph& graph)
{
	openList.Clear();
	closedList.clear();
	g.clear();
	parent.clear();
	opened.clear();
	closed.clear();

	const int totalResize = graph.GetColumns() * graph.GetRows();
	parent.resize(totalResize);
	g.resize(totalResize, 0.0f);
	opened.resize(totalResize);
	closed.resize(totalResize);
}

Path Dijkstras::Search(const Graph& graph, const Coord& start, const Coord& end,
	std::function<bool(Coord)> isBlocked,
	std::function<float(Coord, Coord)> getCost)
{
	Reset(graph);

	//-  Add start to the open list;
	openList.Push(start, 0.0f);
	opened[graph.GetIndex(start)] = true;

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
					if (opened[neighborIndex] && cost >= g[neighborIndex])
					{
						continue;
					}

					// A new node, or a cheaper way to a known one (edge relaxation)
					opened[neighborIndex] = true;
					parent[neighborIndex] = current;
					g[neighborIndex] = cost;
					openList.Push(neighbor, cost);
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
		for (auto node : trace)
		{
			path.push_back(node);
		}
	}

	return path;
}

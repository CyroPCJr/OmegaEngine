#pragma once

#include "Graph.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace Omega::AI
{
	// The nodes that a search still has to visit, as a binary heap. The cheapest node comes out first, and the oldest
	// one among nodes with the same cost.
	// When the cost of a node goes down, push it again: the old entry comes out later, when the node is already closed,
	// and the search skips it. This is cheaper than looking for the old entry.
	class OpenList
	{
	public:
		void Clear()
		{
			mEntries.clear();
			mNextOrder = 0;
		}

		bool IsEmpty() const { return mEntries.empty(); }

		void Push(const Coord& coord, float cost)
		{
			mEntries.push_back({ coord, cost, mNextOrder++ });
			std::push_heap(mEntries.begin(), mEntries.end(), ComesLater);
		}

		// The list cannot be empty
		Coord Pop()
		{
			std::pop_heap(mEntries.begin(), mEntries.end(), ComesLater);
			const Coord coord = mEntries.back().coord;
			mEntries.pop_back();
			return coord;
		}

	private:
		struct Entry
		{
			Coord coord;
			float cost = 0.0f;
			uint32_t order = 0;
		};

		static bool ComesLater(const Entry& a, const Entry& b)
		{
			return a.cost != b.cost ? a.cost > b.cost : a.order > b.order;
		}

		std::vector<Entry> mEntries;
		uint32_t mNextOrder = 0;
	};
}

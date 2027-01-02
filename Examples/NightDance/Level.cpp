#include "Level.h"

using namespace NightDance;
using namespace Omega::AI;
using namespace Omega::Math;

namespace
{
	// # is a wall, P the player, D a dancer, G a guard and C a crate. The first line is the farthest from the camera.
	constexpr std::string_view MAP[] =
	{
		"###################",
		"#P..#.....#......D#",
		"#...#..C..#..##...#",
		"#...#.....#..#....#",
		"#..C..##.....#..C.#",
		"###...#D...C.#....#",
		"#.....####.#.#..###",
		"#.G...#......#....#",
		"#..##.#..C........#",
		"#..#.....##.###.#.#",
		"#D.#.....#....G.#.#",
		"#..C..G..#...C..D.#",
		"###################",
	};
	constexpr int ROWS = static_cast<int>(std::size(MAP));
	constexpr int COLUMNS = static_cast<int>(MAP[0].size());

	constexpr char GetCell(int x, int y)
	{
		return MAP[ROWS - 1 - y][static_cast<size_t>(x)];
	}
}

Level::Level()
{
	mGraph.Resize(COLUMNS, ROWS);
	mBlocked.resize(static_cast<size_t>(mGraph.GetNodeSize()));
	for (int y = 0; y < ROWS; ++y)
	{
		for (int x = 0; x < COLUMNS; ++x)
		{
			const Coord coord{ x, y };
			const char cell = GetCell(x, y);
			mBlocked[mGraph.GetIndex(coord)] = cell == '#' || cell == 'D';
			// Without the diagonals, the guards do not cut the corners
			std::erase_if(mGraph.GetNode(coord)->neighbors, [&coord](const Coord& other) { return other.x != coord.x && other.y != coord.y; });

			const Vector2 center = GetCenter(coord);
			switch (cell)
			{
			case 'P': mPlayer = center; break;
			case 'D': mDancers.push_back(center); break;
			case 'G': mGuards.push_back(center); break;
			case 'C': mCrates.push_back(center); break;
			default: break;
			}
		}
	}
	AddWalls();
}

// Joins the cells in as few rectangles as it can, because each one is drawn and tested against the bodies
void Level::AddWalls()
{
	std::vector<bool> done(mBlocked.size());
	const auto isFree = [&](int x, int y) { return GetCell(x, y) == '#' && !done[mGraph.GetIndex({ x, y })]; };
	for (int y = 0; y < ROWS; ++y)
	{
		for (int x = 0; x < COLUMNS; ++x)
		{
			if (!isFree(x, y)) continue;

			int width = 1;
			while (x + width < COLUMNS && isFree(x + width, y)) ++width;
			int height = 1;
			if (width == 1)
			{
				while (y + height < ROWS && isFree(x, y + height)) ++height;
			}
			for (int i = 0; i < width * height; ++i)
			{
				done[mGraph.GetIndex({ x + (i % width), y + (i / width) })] = true;
			}
			const Vector2 extend = Vector2(static_cast<float>(width), static_cast<float>(height)) * (CELL_SIZE * 0.5f);
			mWalls.push_back({ Vector2(static_cast<float>(x), static_cast<float>(y)) * CELL_SIZE + extend, extend });
		}
	}
}

Vector2 Level::GetSize() const noexcept
{
	return Vector2(static_cast<float>(COLUMNS), static_cast<float>(ROWS)) * CELL_SIZE;
}

std::vector<Vector2> Level::FindPath(const Vector2& from, const Vector2& to, std::span<const Vector2> avoid)
{
	constexpr float AVOID_COST = 10.0f; // in cells
	const Path path = mAStar.Search(mGraph, GetCoord(from), GetCoord(to),
		[this](Coord coord) { return IsBlocked(coord); },
		[avoid](Coord, Coord next)
		{
			const Vector2 center = GetCenter(next);
			const bool isClose = std::ranges::any_of(avoid, [&center](const Vector2& other) { return Distance(other, center) < CELL_SIZE * 1.5f; });
			return isClose ? AVOID_COST : 1.0f;
		},
		[this](Coord next, Coord end) { return mAStar.EstimateCoord(next, end, HeuristicType::Manhattan); });

	std::vector<Vector2> result;
	for (size_t i = 1; i < path.size(); ++i)
	{
		result.push_back(GetCenter(path[i]));
	}
	return result;
}

Vector2 Level::GetRandomPlace(const Vector2& around, int maxCells)
{
	constexpr int MAX_TRIES = 20;
	const Coord center = GetCoord(around);
	for (int i = 0; i < MAX_TRIES; ++i)
	{
		const Coord coord
		{
			Clamp(center.x + mRandom.RandomInt(-maxCells, maxCells), 0, COLUMNS - 1),
			Clamp(center.y + mRandom.RandomInt(-maxCells, maxCells), 0, ROWS - 1)
		};
		if (!IsBlocked(coord)) return GetCenter(coord);
	}
	return around;
}

Coord Level::GetCoord(const Vector2& position) const
{
	return
	{
		Clamp(static_cast<int>(position.x / CELL_SIZE), 0, COLUMNS - 1),
		Clamp(static_cast<int>(position.y / CELL_SIZE), 0, ROWS - 1)
	};
}

Vector2 Level::GetCenter(const Coord& coord) noexcept
{
	return Vector2(static_cast<float>(coord.x) + 0.5f, static_cast<float>(coord.y) + 0.5f) * CELL_SIZE;
}

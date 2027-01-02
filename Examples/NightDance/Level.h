#pragma once

#include <OmegaEngine/Inc/Omega.h>
#include <Math/Inc/RandomHelper.h>

namespace NightDance
{
	// The warehouse, made of square cells. It knows where everything starts and finds the way for the guards.
	// The AI works in two dimensions, so its Y axis is the Z axis of the world.
	class Level final
	{
	public:
		static constexpr float CELL_SIZE = 4.0f;
		static constexpr float WALL_HEIGHT = 3.0f;

		Level();

		// A wall covers a rectangle of cells
		struct Wall
		{
			Omega::Math::Vector2 center;
			Omega::Math::Vector2 extend; // half of the size
		};

		const std::vector<Wall>& GetWalls() const noexcept { return mWalls; }
		const std::vector<Omega::Math::Vector2>& GetCrates() const noexcept { return mCrates; }
		const std::vector<Omega::Math::Vector2>& GetDancers() const noexcept { return mDancers; }
		const std::vector<Omega::Math::Vector2>& GetGuards() const noexcept { return mGuards; }
		const Omega::Math::Vector2& GetPlayer() const noexcept { return mPlayer; }
		Omega::Math::Vector2 GetSize() const noexcept;

		// The centers of the cells to go through, without the one where it starts. Empty when there is no way.
		// It stays away from the cells in avoid when there is another way.
		std::vector<Omega::Math::Vector2> FindPath(const Omega::Math::Vector2& from, const Omega::Math::Vector2& to,
			std::span<const Omega::Math::Vector2> avoid = {});

		// The center of a cell where a guard can go, at most some cells away on each axis
		Omega::Math::Vector2 GetRandomPlace(const Omega::Math::Vector2& around, int maxCells);

	private:
		void AddWalls();
		Omega::AI::Coord GetCoord(const Omega::Math::Vector2& position) const;
		static Omega::Math::Vector2 GetCenter(const Omega::AI::Coord& coord) noexcept;
		bool IsBlocked(const Omega::AI::Coord& coord) const { return mBlocked[mGraph.GetIndex(coord)]; }

		Omega::AI::Graph mGraph;
		Omega::AI::AStar mAStar;
		Omega::Math::RandomHelper mRandom;
		std::vector<bool> mBlocked; // for the guards

		std::vector<Wall> mWalls;
		std::vector<Omega::Math::Vector2> mCrates;
		std::vector<Omega::Math::Vector2> mDancers;
		std::vector<Omega::Math::Vector2> mGuards;
		Omega::Math::Vector2 mPlayer;
	};
}

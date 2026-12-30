#include "Precompiled.h"
#include "AIWorld.h"

using namespace Omega::AI;
using namespace Omega::Math;
using namespace Omega::Graphics;

// only translate unit can see
// internal linkage
namespace
{
	// Positions outside of the world belong to the nearest cell
	unsigned int GetCellIndex(float position, float cellSize, unsigned int cellCount)
	{
		return static_cast<unsigned int>(Clamp(position / cellSize, 0.0f, static_cast<float>(cellCount - 1)));
	}

	float WrapCoordinate(float position, float size)
	{
		const float wrapped = position - std::floor(position / size) * size;
		return wrapped < size ? wrapped : 0.0f; // rounding can give the size itself
	}

	template<class Element>
	std::vector<Element*> GetElements(
		const PartitionGrid<Entity>& grid,
		const Circle& range,
		float cellSize,
		uint32_t typeId
	)
	{
		std::vector<Element*> elements;
		const unsigned int minX = GetCellIndex(range.center.x - range.radius, cellSize, grid.GetColumns());
		const unsigned int maxX = GetCellIndex(range.center.x + range.radius, cellSize, grid.GetColumns());
		const unsigned int minY = GetCellIndex(range.center.y - range.radius, cellSize, grid.GetRows());
		const unsigned int maxY = GetCellIndex(range.center.y + range.radius, cellSize, grid.GetRows());

		for (unsigned int y = minY; y <= maxY; ++y)
		{
			for (unsigned int x = minX; x <= maxX; ++x)
			{
				auto& cell = grid.GetCell(x, y);
				for (auto& element : cell)
				{
					if (element->GetTypeId() == typeId)
					{
						elements.push_back(static_cast<Element*>(element));
					}
				}
			}
		}
		return elements;
	}
}

void AIWorld::Initialize(const Settings& settings)
{
	mSettings = settings;
	OMEGAASSERT(settings.partitionGridSize > 0.0f, "[AIWorld] Partition grid size must be greater than zero.");
	const int columns = static_cast<int>(std::ceil(settings.worldSize.x / settings.partitionGridSize));
	const int row = static_cast<int>(std::ceil(settings.worldSize.y / settings.partitionGridSize));
	mPartitionGrid.Resize(columns, row);
}

void AIWorld::Update()
{
	mPartitionGrid.ClearCells();
	for (const auto& entity : mEntityList)
	{
		const unsigned int column = GetCellIndex(entity->position.x, mSettings.partitionGridSize, mPartitionGrid.GetColumns());
		const unsigned int row = GetCellIndex(entity->position.y, mSettings.partitionGridSize, mPartitionGrid.GetRows());
		mPartitionGrid.GetCell(column, row).push_back(entity);
	}
}

void AIWorld::RegisterEntity(Entity* entity)
{
	mEntityList.push_back(entity);
}

void AIWorld::UnRegisterEntity(Entity* entity)
{
	if (auto iter = std::find(mEntityList.begin(), mEntityList.end(), entity);
		iter != mEntityList.end())
	{
		std::iter_swap(iter, mEntityList.end() - 1);
		mEntityList.pop_back();
	}
}

void AIWorld::AddObstacles(const Circle& obstacles)
{
	mObstacles.push_back(obstacles);
}

void AIWorld::AddWalls(const LineSegment& walls)
{
	mWalls.push_back(walls);
}

void AIWorld::AddPaths(const Paths& paths)
{
	mPaths = paths;
}

EntitieList AIWorld::GetEntities(const Circle& range, uint32_t typeId)
{
	return GetElements<Entity>(mPartitionGrid, range, mSettings.partitionGridSize, typeId);
}

AgentList AIWorld::GetNeighborhood(const Circle& range, uint32_t typeId)
{
	return GetElements<Agent>(mPartitionGrid, range, mSettings.partitionGridSize, typeId);
}

bool AIWorld::HasLineOfSight(const Vector2& start, const Vector2& end) const
{
	LineSegment line{ start,end };
	for (const auto& wall : mWalls)
	{
		// mean not touch any things
		if (Intersect(line, wall))
		{
			return false;
		}
	}
	for (const auto& obstacle : mObstacles)
	{
		if (Intersect(line, obstacle))
		{
			return false;
		}
	}
	return true;
}

void AIWorld::DebugDraw() const
{
	for (const auto& obstacle : mObstacles)
	{
		SimpleDraw::AddScreenCircle(obstacle.center, obstacle.radius, Colors::Cyan);
	}

	for (const auto& wall : mWalls)
	{
		SimpleDraw::AddScreenLine(wall.from, wall.to, Colors::Cyan);
	}

	const float cellSize = mSettings.partitionGridSize;
	for (unsigned int row = 0; row < mPartitionGrid.GetRows(); ++row)
	{
		for (unsigned int column = 0; column < mPartitionGrid.GetColumns(); ++column)
		{
			const float left = static_cast<float>(column) * cellSize;
			const float top = static_cast<float>(row) * cellSize;
			SimpleDraw::AddScreenRect({ left, top, left + cellSize, top + cellSize }, Colors::DarkOrange);
		}
	}

	for (size_t i = 0, size = mPaths.size(); i < size; ++i)
	{
		SimpleDraw::AddScreenLine(mPaths[i], mPaths[(i + 1) % size] , Colors::Gray);
	}

}

uint32_t AIWorld::GetNextId()
{
	OMEGAASSERT(mNextId < UINT32_MAX, "Run out of ids!");
	return mNextId++;
}

void AIWorld::WrapAround(Vector2& position) const
{
	position.x = WrapCoordinate(position.x, mSettings.worldSize.x);
	position.y = WrapCoordinate(position.y, mSettings.worldSize.y);
}

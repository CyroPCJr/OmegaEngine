#include "TileMap.h"

#include <imgui.h>
#include <fstream>

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;
using namespace Omega::Input;

void TileMap::Load()
{
	auto& renderer = RendererManager::Get()->get();

	mTextureIds[0] = renderer.LoadTexture("Sprites/grass.png");
	mTextureIds[1] = renderer.LoadTexture("Sprites/stone.png");
	mTextureIds[2] = renderer.LoadTexture("Sprites/tree0.png");
	mTextureIds[3] = renderer.LoadTexture("Sprites/tree1.png");
	mTextureIds[4] = renderer.LoadTexture("Sprites/tree2.png");
	mTextureIds[5] = renderer.LoadTexture("Sprites/tree3.png");

	mColumns = 25;
	mRows = 20;
	mTiles.resize(static_cast<size_t>(mColumns * mRows), 0);
	mGraph.Resize(mColumns, mRows);

	mNodes = mGraph.GetListNode();
}

void TileMap::UnLoad()
{
	mTiles.clear();
}

void TileMap::Update(float deltaTime)
{
	mFps = 1.0f / deltaTime;
	auto& inputSystem = InputSystem::Get()->get();

	const int mouseX = inputSystem.GetMouseScreenX();
	const int mouseY = inputSystem.GetMouseScreenY();
	const int column = mouseX / mTileSize;
	const int row = mouseY / mTileSize;
	// The clicks on the settings do not change the map
	if (mouseX < 0 || mouseY < 0 || column >= mColumns || row >= mRows || ImGui::GetIO().WantCaptureMouse)
	{
		return;
	}

	if (inputSystem.IsMousePressed(MouseButton::LBUTTON))
	{
		const int idxClick = GetIndex(column, row);
		if (mTiles[idxClick] < static_cast<int>(mTextureIds.size()) - 1)
		{
			mTiles[idxClick]++;
		}
		else
		{
			mTiles[idxClick] = 0;
		}

	}

	if (inputSystem.IsMousePressed(MouseButton::RBUTTON))
	{
		if (mBeginCoord)
		{
			mBeginCoord = false;
			mSettingData.coordStart = { column, row };
		}

		if (mEndCoord)
		{
			mEndCoord = false;
			mSettingData.coordEnd = { column, row };
		}
	}
}

void TileMap::Render()
{
	RenderGridBoardNeighbors();
	RenderAIPath(mSettingData.types);
}

void TileMap::DebugUI()
{
	ImVec4 mYellowColor = { 1,1,0,1 };
	ImGui::Begin("AI Settings", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	ImGui::TextColored(mYellowColor, "FPS: %.2f", mFps);
	ImGui::Separator();
	ImGui::Checkbox("Show grid", &mShowGraph);

	if (ImGui::Button("Start Coordinates"))
	{
		mBeginCoord = true;
	}

	if (!mBeginCoord)
	{
		SimpleDraw::AddScreenCircle(GetPosition(static_cast<float>(mSettingData.coordStart.x), static_cast<float>(mSettingData.coordStart.y)), mCircleSize, Colors::Red);
	}

	ImGui::SameLine();
	ImGui::Text("X:");
	ImGui::SameLine();
	ImGui::Text("%d", mSettingData.coordStart.x);
	ImGui::SameLine();
	ImGui::Text("Y:");
	ImGui::SameLine();
	ImGui::Text("%d", mSettingData.coordStart.y);

	if (ImGui::Button("End Coordinates"))
	{
		mEndCoord = true;
	}

	if (!mEndCoord)
	{
		SimpleDraw::AddScreenCircle(GetPosition(static_cast<float>(mSettingData.coordEnd.x), static_cast<float>(mSettingData.coordEnd.y)), mCircleSize, Colors::Blue);
	}

	ImGui::SameLine();
	ImGui::Text("X:");
	ImGui::SameLine();
	ImGui::Text("%d", mSettingData.coordEnd.x);
	ImGui::SameLine();
	ImGui::Text("Y:");
	ImGui::SameLine();
	ImGui::Text("%d", mSettingData.coordEnd.y);

	ImGui::Separator();
	ImGui::InputText("Map file", mMapFileName.data(), mMapFileName.size());
	if (ImGui::Button("Save map"))
	{
		SaveMap(mMapFileName.data());
	}
	ImGui::SameLine();
	if (ImGui::Button("Load map"))
	{
		LoadMap(mMapFileName.data());
	}
	ImGui::Separator();

	if (ImGui::CollapsingHeader("BFS: Breath-First Search", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::Button("Run BFS"))
		{
			mSettingData.types = Types::Bfs;
			mSettingData.path.clear();
			mSettingData.path = mBFS.Search(mGraph, mSettingData.coordStart, mSettingData.coordEnd, [this](AI::Coord coord)
			{
				return mTiles[GetIndex(coord.x, coord.y)];
			});
		}

	}

	ImGui::Separator();

	if (ImGui::CollapsingHeader("DFS: Depth-First Search", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::Button("Run DFS"))
		{
			mSettingData.types = Types::Dfs;
			mSettingData.path.clear();
			mSettingData.path = mDFS.Search(mGraph, mSettingData.coordStart, mSettingData.coordEnd, [this](AI::Coord coord)
			{
				return mTiles[GetIndex(coord.x, coord.y)];
			});

		}
	}

	ImGui::Separator();

	if (ImGui::CollapsingHeader("Dijkstras", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::Button("Run Dijkstras"))
		{
			mSettingData.types = Types::Dijkstras;
			mSettingData.path.clear();
			auto funcIsBlocked = [this](AI::Coord coord)
			{
				return mTiles[GetIndex(coord.x, coord.y)];
			};

			auto funcIsCost = [](AI::Coord to, AI::Coord from)
			{
				return (to.x != from.x && to.y != from.y) ? 1.4142f : 1.0f;
			};

			mSettingData.path = mDijkstras.Search(mGraph, mSettingData.coordStart, mSettingData.coordEnd, funcIsBlocked, funcIsCost);

		}
	}

	ImGui::Separator();

	if (ImGui::CollapsingHeader("AStar", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::RadioButton("Euclidian", &mSettingData.AStarType, 0);
		ImGui::RadioButton("Manhattan", &mSettingData.AStarType, 1);
		ImGui::RadioButton("Chebyshev", &mSettingData.AStarType, 2);

		if (ImGui::Button("Run AStar"))
		{
			mSettingData.types = Types::AStar;
			mSettingData.path.clear();
			auto funcIsBlocked = [this](AI::Coord coord)
			{
				return mTiles[GetIndex(coord.x, coord.y)];
			};

			auto funcIsCost = [](AI::Coord to, AI::Coord from)
			{
				return (to.x != from.x && to.y != from.y) ? 1.4142f : 1.0f;
			};

			auto funcHeuristic = [this](AI::Coord to, AI::Coord from)
			{

				return mAStar.EstimateCoord(to, from,
					static_cast<AI::HeuristicType>(mSettingData.AStarType));
			};

			mSettingData.path = mAStar.Search(mGraph, mSettingData.coordStart, mSettingData.coordEnd, funcIsBlocked, funcIsCost, funcHeuristic);

		}
	}

	ImGui::End();
}

void TileMap::SaveMap(const std::filesystem::path& fileName) const
{
	std::ofstream file(fileName);
	file << "Rows: " << mRows << "\nColumns: " << mColumns << '\n';
	for (int y = 0; y < mRows; ++y)
	{
		for (int x = 0; x < mColumns; ++x)
		{
			file << mTiles[GetIndex(x, y)];
		}
		file << '\n';
	}
	if (!file)
	{
		LOG("[TileMap] Failed to save %s.", fileName.string().c_str());
	}
}

void TileMap::LoadMap(const std::filesystem::path& fileName)
{
	std::ifstream file(fileName);
	std::string label;
	int rows = 0;
	int columns = 0;
	file >> label >> rows >> label >> columns;

	// The graph has the size of the first map
	bool isValid = file && rows == mRows && columns == mColumns;
	std::vector<int> tiles(mTiles.size());
	for (size_t i = 0; isValid && i < tiles.size(); ++i)
	{
		char tile = '0';
		file >> tile;
		tiles[i] = tile - '0';
		isValid = file && tiles[i] >= 0 && tiles[i] < static_cast<int>(mTextureIds.size());
	}
	if (!isValid)
	{
		LOG("[TileMap] %s is not a map with %d rows and %d columns.", fileName.string().c_str(), mRows, mColumns);
		return;
	}
	mTiles = std::move(tiles);
}

void TileMap::RenderAIPath(const Types& types)
{
	Color color;
	std::list<AI::Coord> closedList;
	std::vector<AI::Coord> parentList;

	switch (types)
	{
	case Types::Bfs:
	{
		color = Colors::Blue;
		closedList = mBFS.GetClosedList();
		parentList = mBFS.GetParentList();
	}
	break;
	case Types::Dfs:
	{
		color = Colors::Crimson;
		closedList = mDFS.GetClosedList();
		parentList = mDFS.GetParentList();
	}
	break;
	case Types::Dijkstras:
	{
		color = Colors::Silver;
		closedList = mDijkstras.GetClosedList();
		parentList = mDijkstras.GetParentList();
	}
	break;
	case Types::AStar:
	{
		color = Colors::Salmon;
		closedList = mAStar.GetClosedList();
		parentList = mAStar.GetParentList();
	}
	break;
	default:
		break;
	}

	// Draw the close list
	for (auto& node : closedList)
	{
		auto& parentNode = parentList[mGraph.GetIndex(node)];
		if (parentNode.isValid())
		{
			SimpleDraw::AddScreenLine(GetPosition(static_cast<float>(node.x), static_cast<float>(node.y)),
				GetPosition(static_cast<float>(parentNode.x), static_cast<float>(parentNode.y)),
				Colors::DarkGreen);
		}
	}

	// Draw the open list
	const int size = static_cast<int>(mSettingData.path.size());
	if (size > 0)
	{
		SimpleDraw::AddScreenCircle(GetPosition(static_cast<float>(mSettingData.coordStart.x), static_cast<float>(mSettingData.coordStart.y)), mCircleSize, Colors::Red);
		SimpleDraw::AddScreenCircle(GetPosition(static_cast<float>(mSettingData.coordEnd.x), static_cast<float>(mSettingData.coordEnd.y)), mCircleSize, Colors::Blue);
	}

	for (int i = 0; i + 1 < size; ++i)
	{
		auto& to = mSettingData.path[i];
		auto& from = mSettingData.path[i + 1];

		Math::Vector2 pos = GetPosition(static_cast<float>(to.x), static_cast<float>(to.y));
		Math::Vector2 vec = GetPosition(static_cast<float>(from.x), static_cast<float>(from.y));
		SimpleDraw::AddScreenLine(pos, vec, color);
	}
}

void TileMap::RenderGridBoardNeighbors()
{
	for (int y = 0; y < mRows; ++y)
	{
		for (int x = 0; x < mColumns; ++x)
		{

			const int index = GetIndex(x, y);
			Vector2 pos = { static_cast<float>(x) * mTileSize,  static_cast<float>(y) * mTileSize };

			RendererManager::Get()->get().DrawSprite(mTextureIds[mTiles[index]], pos, 0.0f, Pivot::TopLeft);

			if (mShowGraph)
			{
				const int size = static_cast<int>(mNodes[index].neighbors.size());
				for (int i = 0; i < size; ++i)
				{
					auto& nodes = mNodes[index].neighbors[i];
					Math::Vector2 vec = GetPosition(static_cast<float>(nodes.x), static_cast<float>(nodes.y));

					SimpleDraw::AddScreenLine(pos + static_cast<float>(mTileHalfSize), vec, Colors::Gray);
				}
			}
		}
	}
}

/*
Notes in class
31/01/2020

pathfinding = graph search
OpenList = add the neighbors
ClosedList = node already checked
They are both have in common a parents

*/

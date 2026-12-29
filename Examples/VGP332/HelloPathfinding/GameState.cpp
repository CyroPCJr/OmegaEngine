#include "GameState.h"

using namespace PathFinding;
using namespace Omega::Graphics;

void GameState::Initialize()
{
	mTileMap.Load();
}

void GameState::Terminate()
{
	mTileMap.UnLoad();
}

void GameState::Update(float deltaTime)
{
	mTileMap.Update(deltaTime);
}

void GameState::Render()
{
	mTileMap.Render();
}

void GameState::DebugUI()
{
	// After the sprites, which are only drawn at the end of Render, so that the lines are over them
	SimpleDraw::Render(mCamera);
	mTileMap.DebugUI();
}

#include "GameState.h"
#include "Cat.h"

#include <imgui.h>

using namespace FSM;
using namespace Omega::Graphics;

void GameState::Initialize()
{
	GraphicsSystem::Get()->get().SetClearColor(Colors::Black);
	mCat.Load();
}

void GameState::Terminate()
{
	mCat.UnLoad();
}

void GameState::Update(float deltaTime)
{
	mCat.Update(deltaTime);
}

void GameState::Render()
{


}

void GameState::DebugUI()
{

}

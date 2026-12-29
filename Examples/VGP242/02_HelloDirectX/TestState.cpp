#include "TestState.h"

using namespace Omega::Graphics;
using namespace Omega::Input;

void RedState::Initialize()
{
	GraphicsSystem::Get()->get().SetClearColor(Colors::Red);
}

void RedState::Update([[maybe_unused]] float deltaTime)
{
	if (InputSystem::Get()->get().IsKeyPressed(KeyCode::SPACE))
	{
		Omega::MainApp().ChangeState("BlueState");
	}
}

void BlueState::Initialize()
{
	GraphicsSystem::Get()->get().SetClearColor(Colors::Blue);
}

void BlueState::Update([[maybe_unused]] float deltaTime)
{
	if (InputSystem::Get()->get().IsKeyPressed(KeyCode::SPACE))
	{
		Omega::MainApp().ChangeState("RedState");
	}
}

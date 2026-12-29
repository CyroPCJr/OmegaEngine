#include "Cat.h"

using namespace FSM;
using namespace Omega::Input;
using namespace Omega::Graphics;
using namespace Omega::AI;

namespace
{
	void DrawText(const std::wstring& text, float y, float size, const Color& color)
	{
		RendererManager::Get()->get().DrawScreenText(text, { 100.0f, y }, size, color);
	}
}

Cat::Cat(AIWorld& world)
	: Agent(world, 0u)
{
}

void Cat::Load()
{
	mStateMachine = std::make_unique <StateMachine<Cat>>(*this);
	mStateMachine->AddState<IdleState>("Idle");
	mStateMachine->AddState<WalkState>("Walk");
	mStateMachine->ChangeState("Idle");
}

void Cat::UnLoad()
{
	mStateMachine.reset();
}

void Cat::Update(float deltaTime)
{
	const auto& input = InputSystem::Get()->get();

	if (input.IsKeyDown(KeyCode::A))
	{
		mStateMachine->ChangeState("Idle");
	}

	if (input.IsKeyDown(KeyCode::D))
	{
		mStateMachine->ChangeState("Walk");
	}
	mStateMachine->Update(deltaTime);
}

void Cat::Idle()
{
	SetMessageCat(L"[Cat] Idle State");
}

void Cat::Walk()
{
	SetMessageCat(L"[Cat] Walk State");
}


// ------------------ Idle State-------------------------- - //
void IdleState::Enter(Cat& agent)
{
	agent.Idle();
}

void IdleState::Update(Cat& agent, float deltaTime)
{
	DrawText(agent.GetMessageCat(), 100.0f, 20.0f, Colors::Blue);
	currentTime += deltaTime;
	const std::wstring message = L"[Idle] time idle = " + std::to_wstring(currentTime);
	DrawText(message, 120.0f, 25.0f, Colors::Red);
}

void IdleState::Exit([[maybe_unused]] Cat& agent)
{
	currentTime = 0.0f;
}


//------------------ Walk State --------------------------- //
void WalkState::Enter(Cat& agent)
{
	agent.Walk();
}

void WalkState::Update(Cat& agent, float deltaTime)
{
	DrawText(agent.GetMessageCat(), 100.0f, 20.0f, Colors::Blue);
	currentTime += deltaTime;
	const std::wstring message = L"[Walk] time walking = " + std::to_wstring(currentTime);
	DrawText(message, 120.0f, 25.0f, Colors::Red);
}

void WalkState::Exit([[maybe_unused]] Cat& agent)
{
	currentTime = 0.0f;
}

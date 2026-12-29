#pragma once

#include <OmegaEngine/Inc/Omega.h>

namespace FSM
{
	class Cat : public Omega::AI::Agent
	{
	public:

		explicit Cat(Omega::AI::AIWorld& world);
		~Cat() override = default;
		void Load();
		void UnLoad();

		void Update(float deltaTime);

		void Idle();
		void Walk();

		void SetMessageCat(std::wstring_view message) { mMessage = message; }
		const std::wstring& GetMessageCat() const { return mMessage; }

	private:
		std::wstring mMessage;
		std::unique_ptr<Omega::AI::StateMachine<Cat>> mStateMachine;
	};

	class IdleState : public Omega::AI::State<Cat>
	{
	public:
		void Enter(Cat& agent) override;
		void Update(Cat& agent, float deltaTime) override;
		void Exit(Cat& agent) override;
	private:
		float currentTime = 0.0f;
	};

	class WalkState : public Omega::AI::State<Cat>
	{
	public:
		void Enter(Cat& agent) override;
		void Update(Cat& agent, float deltaTime) override;
		void Exit(Cat& agent) override;
	private:
		float currentTime = 0.0f;
	};

}

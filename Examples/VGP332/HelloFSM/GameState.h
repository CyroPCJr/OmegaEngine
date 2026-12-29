#pragma once
#include "Cat.h"

#include <OmegaEngine/Inc/Omega.h>

namespace FSM
{
	class GameState : public Omega::AppState
	{
	public:
		void Initialize() override;
		void Terminate() override;

		void Update(float deltaTime) override;
		void Render() override;
		void DebugUI() override;
	private:
		Omega::AI::AIWorld mWorld;
		Cat mCat{ mWorld };
	};
}

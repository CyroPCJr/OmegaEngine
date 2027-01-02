#pragma once

#include "Level.h"

namespace NightDance
{
	// Roll a mirror ball through a dark warehouse, wake up the dancers and run from the guards.
	// This class builds the scene and has the rules. What each object does is in its component.
	class GameState final : public Omega::AppState
	{
	public:
		void Initialize() override;
		void Terminate() override;

		void Update(float deltaTime) override;
		void Render() override;

	private:
		enum class Phase
		{
			Playing,
			Won,
			Lost
		};

		void BindActions();
		void CreateWarehouse();

		// The objects of a round. Starting another one destroys them and creates them again.
		void StartRound();
		void EndRound();
		Omega::GameObjectHandle CreateCrate(const Omega::Math::Vector2& position);
		void CreatePlayer();
		void CreateDancer(const Omega::Math::Vector2& position, size_t index);
		void CreateGuard(const Omega::Math::Vector2& position);

		void WakeUpDancers();
		void CatchPlayer();
		void Win();
		void UpdateMusic(float deltaTime);
		void UpdateCamera(float deltaTime);

		Level mLevel;
		Omega::AI::AIWorld mAIWorld;
		Omega::Input::InputActionMap mActions;

		Omega::GameWorld mWorld;
		Omega::CameraService* mCameraService = nullptr;

		Omega::GameObjectHandle mPlayer;
		Omega::GameObjectHandle mPlayerLight;
		std::vector<Omega::GameObjectHandle> mCrates;
		std::vector<Omega::GameObjectHandle> mDancers;
		std::vector<Omega::GameObjectHandle> mGuards;

		Phase mPhase = Phase::Playing;
		size_t mAwakeCount = 0;
		int mLives = 0;
		float mTime = 0.0f; // of the round
		float mAlertTime = 0.0f; // until the calm music comes back
		bool mAlertMusic = false;
		Omega::Math::Vector3 mCameraTarget;
		Omega::Math::Vector3 mCameraOffset;
	};
}

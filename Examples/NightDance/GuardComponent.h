#pragma once

#include <OmegaEngine/Inc/Omega.h>

namespace NightDance
{
	class Level;
	class PlayerComponent;

	// A tank that walks around the warehouse and runs after the ball when it sees it. It needs a RigidBodyComponent
	// without mass, so that nothing stops it and it pushes the crates, and an AudioSourceComponent for the engine.
	class GuardComponent final : public Omega::Component
	{
	public:
		META_DERIVED_DECLARE

		enum class Mode
		{
			Patrol, // from one random place to another
			Chase,
			Search, // goes to where it saw or heard the player, and looks around
			Off
		};

		void Initialize() override;
		void Terminate() override;
		void Update(float deltaTime) override;

		// Goes there, unless it already sees the player
		void Hear(const Omega::Math::Vector2& position);
		void TurnOff();

		Mode GetMode() const noexcept { return mMode; }
		const Omega::Math::Vector2& GetPosition() const noexcept { return mAgent->position; }
		bool Touches(const PlayerComponent& other) const;

		// Set these before the object is initialized
		Level* level = nullptr;
		Omega::AI::AIWorld* aiWorld = nullptr;
		const PlayerComponent* player = nullptr;
		const std::vector<Omega::GameObjectHandle>* crates = nullptr; // they hide the player
		const std::vector<Omega::GameObjectHandle>* guards = nullptr; // to stay away from the others
		Omega::GameObjectHandle light; // with a SpotLightComponent

	private:
		// The states of the StateMachine. They are in the .cpp.
		struct PatrolState;
		struct ChaseState;
		struct SearchState;
		struct OffState;

		bool CanSeePlayer() const;
		Omega::Math::Vector2 GetPlayerPosition() const;

		void SetPath(const Omega::Math::Vector2& target);
		// Returns false at the end of the path
		bool FollowPath(float deltaTime, float maxSpeed);
		bool IsBehindAnother() const; // and both go to the same side
		void Stop();
		void Turn(const Omega::Math::Vector2& direction);
		void SetMode(Mode mode, const Omega::Graphics::Color& color);

		std::optional<Omega::AI::Agent> mAgent;
		std::optional<Omega::AI::SteeringModule> mSteering;
		std::optional<Omega::AI::StateMachine<GuardComponent>> mStates;
		Mode mMode = Mode::Patrol;

		Omega::TransformComponent* mTransform = nullptr;
		Omega::Physics::RigidBody* mBody = nullptr;
		Omega::AudioSourceComponent* mEngine = nullptr;

		std::vector<Omega::Math::Vector2> mPath; // the next place is the last one
		Omega::Math::Vector2 mTarget; // where it saw or heard the player
	};
}

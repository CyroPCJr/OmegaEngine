#pragma once

#include <OmegaEngine/Inc/Omega.h>

namespace NightDance
{
	// The mirror ball. It needs a RigidBodyComponent, and the forces make it roll.
	class PlayerComponent final : public Omega::Component
	{
	public:
		META_DERIVED_DECLARE

		static constexpr float RADIUS = 0.8f;

		void Initialize() override;
		void Update(float deltaTime) override;

		// Puts the ball back at the start. The guards ignore it for some time.
		void Respawn();
		bool IsSafe() const noexcept { return mSafeTime > 0.0f; }

		const Omega::Math::Vector3& GetPosition() const noexcept { return mTransform->position; }

		// Set these before the object is initialized
		const Omega::Input::InputActionMap* actions = nullptr;
		const std::vector<Omega::GameObjectHandle>* crates = nullptr; // the ball can jump from them

		bool canMove = true;

	private:
		bool IsOnGround() const;

		Omega::TransformComponent* mTransform = nullptr;
		Omega::Physics::RigidBody* mBody = nullptr;
		Omega::Math::Vector3 mStart;
		float mSafeTime = 0.0f;
	};
}

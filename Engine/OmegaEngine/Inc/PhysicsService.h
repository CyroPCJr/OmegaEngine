#pragma once

#include "Service.h"

namespace Omega
{
	class RigidBodyComponent;

	// Moves the objects that have a RigidBodyComponent
	class PhysicsService final : public Service
	{
	public:
		META_DERIVED_DECLARE

		void Terminate() override;

		void Update(float deltaTime) override;

		// For the settings, the static environment and the particles. Do not call Clear() while there are
		// objects with a RigidBodyComponent, because it also removes their bodies.
		Physics::PhysicsWorld& GetPhysicsWorld() noexcept { return mPhysicsWorld; }
		const Physics::PhysicsWorld& GetPhysicsWorld() const noexcept { return mPhysicsWorld; }

	private:
		friend class RigidBodyComponent;
		void Register(RigidBodyComponent& component);
		void Unregister(const RigidBodyComponent& component);

		Physics::PhysicsWorld mPhysicsWorld;
		std::vector<RigidBodyComponent*> mComponents;
	};
}

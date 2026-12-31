#pragma once

#include "Component.h"

namespace Omega
{
	class ColliderComponent;
	class PhysicsService;
	class TransformComponent;

	// Makes the object fall, collide and turn. The object needs a TransformComponent and a ColliderComponent, which
	// gives the size, and the world needs a PhysicsService.
	// Changing the transform moves the body. Moving a parent moves only the bodies without mass, because the others
	// follow the physics.
	class RigidBodyComponent final : public Component
	{
	public:
		META_DERIVED_DECLARE

		void Initialize() override;
		void Terminate() override;

		// For velocities and impulses. nullptr before the object is initialized.
		Physics::RigidBody* GetRigidBody() noexcept { return mRigidBody; }
		const Physics::RigidBody* GetRigidBody() const noexcept { return mRigidBody; }

		// Set these before the object is initialized
		float mass = 1.0f; // zero for a floor or a platform, which nothing pushes
		float bounce = 0.2f;
		float friction = 0.5f;
		bool sphere = false; // the shape is ColliderComponent::GetSphere, instead of the box

	private:
		friend class PhysicsService;
		void CopyTransformToBody();
		void CopyBodyToTransform();

		PhysicsService* mPhysicsService = nullptr;
		TransformComponent* mTransformComponent = nullptr;
		const ColliderComponent* mColliderComponent = nullptr;
		Physics::RigidBody* mRigidBody = nullptr;
		int mDepth = 0; // how many parents the object has

		// What this component left in the transform, to notice when something else changes it
		Math::Vector3 mLastPosition = Math::Vector3::Zero;
		Math::Quaternion mLastRotation = Math::Quaternion::Identity;
	};
}

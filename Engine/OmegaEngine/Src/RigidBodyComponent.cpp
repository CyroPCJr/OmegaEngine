#include "Precompiled.h"
#include "RigidBodyComponent.h"

#include "ColliderComponent.h"
#include "GameObject.h"
#include "GameWorld.h"
#include "PhysicsService.h"
#include "TransformComponent.h"

using namespace Omega;
using namespace Omega::Math;
using namespace Omega::Physics;

META_DERIVED_BEGIN(RigidBodyComponent, Component)
	META_FIELD_BEGIN
		META_FIELD(mass, "Mass")
		META_FIELD(bounce, "Bounce")
		META_FIELD(friction, "Friction")
		META_FIELD(sphere, "Sphere")
	META_FIELD_END
META_CLASS_END

void RigidBodyComponent::Initialize()
{
	mTransformComponent = GetOwner().GetComponent<TransformComponent>();
	mColliderComponent = GetOwner().GetComponent<ColliderComponent>();
	mPhysicsService = GetOwner().GetWorld().GetService<PhysicsService>();
	OMEGAASSERT(mTransformComponent != nullptr && mColliderComponent != nullptr,
		"[RigidBodyComponent] -- The object needs a TransformComponent and a ColliderComponent.");
	OMEGAASSERT(mPhysicsService != nullptr, "[RigidBodyComponent] -- The world needs a PhysicsService.");
	if (mTransformComponent == nullptr || mColliderComponent == nullptr || mPhysicsService == nullptr) return;

	RigidBody body = sphere ? RigidBody::CreateSphere(mColliderComponent->GetSphere(), mass)
		: RigidBody::CreateBox(mColliderComponent->GetOBB(), mass);
	body.rotation = Normalize(mTransformComponent->GetWorldRotation());
	body.bounce = bounce;
	body.friction = friction;
	mRigidBody = &mPhysicsService->GetPhysicsWorld().AddRigidBody(body);
	mLastPosition = mTransformComponent->position;
	mLastRotation = mTransformComponent->rotation;
	mPhysicsService->Register(*this);
}

void RigidBodyComponent::Terminate()
{
	if (mRigidBody == nullptr) return;

	mPhysicsService->Unregister(*this);
	mPhysicsService->GetPhysicsWorld().RemoveRigidBody(*mRigidBody);
	mRigidBody = nullptr;
}

void RigidBodyComponent::CopyTransformToBody()
{
	mDepth = 0;
	for (const GameObject* parent = GetOwner().GetParent().Get(); parent != nullptr; parent = parent->GetParent().Get())
	{
		++mDepth;
	}

	const bool moved = mTransformComponent->position != mLastPosition || mTransformComponent->rotation != mLastRotation;
	const bool followsParent = mRigidBody->invMass == 0.0f && mDepth > 0;
	if (moved || followsParent)
	{
		mRigidBody->position = mColliderComponent->GetOBB().center;
		mRigidBody->rotation = Normalize(mTransformComponent->GetWorldRotation());
	}
}

void RigidBodyComponent::CopyBodyToTransform()
{
	const bool canMove = mRigidBody->invMass > 0.0f || mRigidBody->linearVelocity != Vector3::Zero || mRigidBody->angularVelocity != Vector3::Zero;
	if (canMove)
	{
		// The position of the body is the center of the collider
		const Vector3 center = TransformNormal(mColliderComponent->center * mTransformComponent->GetWorldScale(), Matrix4::RotationQuaternion(mRigidBody->rotation));
		mTransformComponent->SetWorldPose(mRigidBody->position - center, mRigidBody->rotation);
	}
	mLastPosition = mTransformComponent->position;
	mLastRotation = mTransformComponent->rotation;
}

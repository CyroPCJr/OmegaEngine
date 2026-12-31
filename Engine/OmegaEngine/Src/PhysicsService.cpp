#include "Precompiled.h"
#include "PhysicsService.h"

#include "RigidBodyComponent.h"

using namespace Omega;

META_DERIVED_BEGIN(PhysicsService, Service)
	META_NO_FIELD
META_CLASS_END

void PhysicsService::Terminate()
{
	OMEGAASSERT(mComponents.empty(), "[PhysicsService] -- There are still objects with rigid bodies.");
	mPhysicsWorld.Clear();
}

void PhysicsService::Update(float deltaTime)
{
	for (RigidBodyComponent* component : mComponents)
	{
		component->CopyTransformToBody();
	}

	mPhysicsWorld.Update(deltaTime);

	// Parents first, because the transform of a child depends on where its parent is
	std::ranges::sort(mComponents, {}, &RigidBodyComponent::mDepth);
	for (RigidBodyComponent* component : mComponents)
	{
		component->CopyBodyToTransform();
	}
}

void PhysicsService::Register(RigidBodyComponent& component)
{
	mComponents.push_back(&component);
}

void PhysicsService::Unregister(const RigidBodyComponent& component)
{
	std::erase(mComponents, &component);
}

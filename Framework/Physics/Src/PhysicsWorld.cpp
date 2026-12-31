#include "Precompiled.h"
#include "PhysicsWorld.h"
#include "Collision.h"
#include "Particle.h"

using namespace Omega;
using namespace Omega::Math;
using namespace Omega::Graphics;
using namespace Omega::Physics;
using namespace Omega::Core;

namespace
{
	void ResolveContact(Particle& particle, const Contact& contact, float drag) noexcept
	{
		Vector3 velocity = particle.position - particle.lastPosition;
		const float normalSpeed = Dot(velocity, contact.normal);
		if (normalSpeed < 0.0f) // A particle that is already leaving keeps its velocity
		{
			const Vector3 velocityPerpendicular = contact.normal * normalSpeed;
			const Vector3 velocityParallel = velocity - velocityPerpendicular;
			velocity = (velocityParallel * (1.0f - drag)) - (velocityPerpendicular * particle.bounce);
		}
		particle.SetPosition(particle.position + (contact.normal * contact.depth));
		particle.SetVelocity(velocity);
	}
}

void PhysicsWorld::Initilize(const Settings& settings) noexcept(false)
{
	mSettings = settings;
}

void PhysicsWorld::Update(float deltaTime)
{
	mTimer += deltaTime;
	while (mTimer >= mSettings.timeStep)
	{
		mTimer -= mSettings.timeStep;

		Integrate();
		SatisfyConstraints();
	}
}

void PhysicsWorld::DebugDraw() const
{
	for (const auto& p : mParticleManager.GetAllParticles())
	{
		SimpleDraw::AddSphere(p->position, p->radius, 4, 5, Colors::Cyan);
	}

	for (const auto& c : mParticleManager.GetConstraints())
	{
		c->DebugDraw();
	}

	for (const auto& obb : mOBBs)
	{
		SimpleDraw::AddOBB(obb, Colors::Red);
	}
}

#pragma region For Enviroment

void PhysicsWorld::AddStaticPlane(const Math::Plane& plane)
{
	mPlanes.emplace_back(plane);
}

void PhysicsWorld::AddStaticPlane(std::initializer_list<Math::Plane> planes)
{
	mPlanes.insert(mPlanes.end(), planes);
}

void PhysicsWorld::AddStaticOBB(const Math::OBB& obb)
{
	mOBBs.emplace_back(obb);
}

void PhysicsWorld::AddStaticOBB(std::initializer_list<Math::OBB> obbs)
{
	mOBBs.insert(mOBBs.end(), obbs);
}

#pragma endregion

void PhysicsWorld::Clear(bool onlyDynamic) noexcept(false)
{
	mParticleManager.Clear();

	if (!onlyDynamic)
	{
		mPlanes.clear();
		mOBBs.clear();
	}
}

void PhysicsWorld::Integrate()
{
	const float timeStepSqr = Math::Sqr(mSettings.timeStep);
	for (auto& p : mParticleManager.GetAllParticles())
	{
		// Accumulate Forces
		p->acceleration = mSettings.gravity;
		const Math::Vector3 displacement = (p->position - p->lastPosition) + (p->acceleration * timeStepSqr);
		p->lastPosition = p->position;
		p->position += displacement;
	}
}

void PhysicsWorld::SatisfyConstraints()
{
	for (int n{ 0 }; n < mSettings.iterations; ++n)
	{
		for (const auto& c : mParticleManager.GetConstraints())
		{
			c->Apply();
		}
	}

	for (const auto& p : mParticleManager.GetAllParticles())
	{
		// A contact changes lastPosition to set the velocity, so keep where the particle really was
		const Vector3 previousPosition = p->lastPosition;
		for (const auto& plane : mPlanes)
		{
			if (const auto contact = Collide(Sphere{ p->position, p->radius }, plane))
			{
				ResolveContact(*p, *contact, mSettings.drag);
			}
		}
		for (const auto& obb : mOBBs)
		{
			if (const auto contact = Collide(Sphere{ p->position, p->radius }, previousPosition, obb))
			{
				ResolveContact(*p, *contact, mSettings.drag);
			}
		}
	}
}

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

	// The normal of the contact points to particle a
	void ResolveContact(Particle& a, Particle& b, const Contact& contact) noexcept
	{
		const float totalInvMass = a.invMass + b.invMass;
		if (totalInvMass <= 0.0f)
		{
			return; // neither particle can move
		}

		Vector3 velocityA = a.position - a.lastPosition;
		Vector3 velocityB = b.position - b.lastPosition;
		const float normalSpeed = Dot(velocityA - velocityB, contact.normal);
		if (normalSpeed < 0.0f) // Particles that are already moving apart keep their velocities
		{
			const float bounce = Math::Min(a.bounce, b.bounce);
			const Vector3 impulse = contact.normal * (-(1.0f + bounce) * normalSpeed / totalInvMass);
			velocityA += impulse * a.invMass;
			velocityB -= impulse * b.invMass;
		}

		const Vector3 correction = contact.normal * (contact.depth / totalInvMass);
		a.SetPosition(a.position + (correction * a.invMass));
		a.SetVelocity(velocityA);
		b.SetPosition(b.position - (correction * b.invMass));
		b.SetVelocity(velocityB);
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
		CollideWithEnvironment();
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
	mPreviousPositions.clear();
	for (auto& p : mParticleManager.GetAllParticles())
	{
		// Accumulate Forces
		p->acceleration = mSettings.gravity;
		const Math::Vector3 displacement = (p->position - p->lastPosition) + (p->acceleration * timeStepSqr);
		p->lastPosition = p->position;
		mPreviousPositions.push_back(p->position);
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
		if (mSettings.particleCollision)
		{
			CollideParticles();
		}
	}
}

void PhysicsWorld::CollideParticles()
{
	mParticleIntervals.clear();
	for (const auto& p : mParticleManager.GetAllParticles())
	{
		mParticleIntervals.push_back({ p->position.x - p->radius, p->position.x + p->radius, p.get() });
	}
	std::ranges::sort(mParticleIntervals, {}, &ParticleInterval::min);

	// In this order, the particles that can touch another one come right after it
	for (auto a = mParticleIntervals.begin(); a != mParticleIntervals.end(); ++a)
	{
		for (auto b = std::next(a); b != mParticleIntervals.end() && b->min < a->max; ++b)
		{
			const Sphere sphereA{ a->particle->position, a->particle->radius };
			const Sphere sphereB{ b->particle->position, b->particle->radius };
			if (const auto contact = Collide(sphereA, sphereB))
			{
				ResolveContact(*a->particle, *b->particle, *contact);
			}
		}
	}
}

void PhysicsWorld::CollideWithEnvironment()
{
	const auto particles = mParticleManager.GetAllParticles();
	for (size_t i = 0; i < particles.size(); ++i)
	{
		const auto& p = particles[i];
		for (const auto& plane : mPlanes)
		{
			if (const auto contact = Collide(Sphere{ p->position, p->radius }, plane))
			{
				ResolveContact(*p, *contact, mSettings.drag);
			}
		}
		for (const auto& obb : mOBBs)
		{
			if (const auto contact = Collide(Sphere{ p->position, p->radius }, mPreviousPositions[i], obb))
			{
				ResolveContact(*p, *contact, mSettings.drag);
			}
		}
	}
}

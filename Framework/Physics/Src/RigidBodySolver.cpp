#include "Precompiled.h"
#include "RigidBodySolver.h"
#include "Collision.h"

using namespace Omega::Math;
using namespace Omega::Physics;

namespace
{
	constexpr int kIterations = 12;
	constexpr float kAllowedDepth = 0.005f; // keeps the contact between bodies at rest
	constexpr float kPushRate = 0.2f; // part of the depth that each step corrects
	constexpr float kMaxPushSpeed = 5.0f;
	constexpr float kMinBounceSpeed = 0.5f; // slower bodies stop instead of bouncing forever

	constexpr float kSamePointDistance = 0.05f;
	constexpr float kSameNormalCosine = 0.95f;

	template<class Contact>
	auto GetBodies(const Contact& contact) noexcept
	{
		return std::pair{ contact.a, contact.b };
	}

	Vector3 GetPerpendicular(const Vector3& normal) noexcept
	{
		// The axis that is farthest from the normal avoids a cross product close to zero
		const Vector3& axis = Abs(normal.x) < 0.57f ? Vector3::XAxis : Vector3::YAxis;
		return Normalize(Cross(normal, axis));
	}
}

void RigidBodySolver::Step(const Bodies& bodies, const std::vector<Plane>& planes, const std::vector<OBB>& obbs, const Vector3& gravity, float timeStep)
{
	mEntries.clear();
	mEntries.push_back({ &mEnvironment });
	for (const auto& body : bodies)
	{
		mEntries.push_back({ body.get() });
		if (body->invMass > 0.0f)
		{
			body->linearVelocity += gravity * timeStep;
		}
	}

	FindContacts(planes, obbs, timeStep);
	ReuseImpulses();
	SolveContacts();
	KeepImpulses();

	for (const Entry& entry : mEntries)
	{
		RigidBody& body = *entry.body;
		body.position += (body.linearVelocity + entry.linearPush) * timeStep;
		const Quaternion turn{ (body.angularVelocity + entry.angularPush) * (0.5f * timeStep), 0.0f };
		body.rotation = Normalize(body.rotation + (turn * body.rotation));
	}
}

void RigidBodySolver::FindContacts(const std::vector<Plane>& planes, const std::vector<OBB>& obbs, float timeStep)
{
	mContacts.clear();
	mIntervals.clear();
	const auto addPoints = [&](size_t a, size_t b, const BoxContact& contact)
	{
		for (size_t i = 0; i < contact.count; ++i)
		{
			AddContact(a, b, contact.points[i].position, contact.normal, contact.points[i].depth, timeStep);
		}
	};
	const auto addSphere = [&](size_t a, size_t b, const std::optional<Contact>& contact)
	{
		if (contact)
		{
			const RigidBody& sphere = *mEntries[a].body;
			AddContact(a, b, sphere.position - (contact->normal * sphere.radius), contact->normal, contact->depth, timeStep);
		}
	};

	for (size_t i = 1; i < mEntries.size(); ++i)
	{
		const RigidBody& body = *mEntries[i].body;
		const Sphere bounds = body.GetBoundingSphere();
		mIntervals.push_back({ bounds.center.x - bounds.radius, bounds.center.x + bounds.radius, i });
		if (body.invMass <= 0.0f) continue; // the environment cannot stop it

		for (const Plane& plane : planes)
		{
			if (body.shape == RigidBody::Shape::Sphere)
			{
				addSphere(i, 0, Collide(bounds, plane));
			}
			else
			{
				addPoints(i, 0, Collide(body.GetOBB(), plane));
			}
		}
		for (const OBB& obb : obbs)
		{
			if (body.shape == RigidBody::Shape::Sphere)
			{
				addSphere(i, 0, Collide(bounds, bounds.center, obb));
			}
			else if (Collide(bounds, bounds.center, obb))
			{
				addPoints(i, 0, Collide(body.GetOBB(), obb));
			}
		}
	}

	// In this order, the bodies that can touch another one come right after it
	std::ranges::sort(mIntervals, {}, &Interval::min);
	for (auto first = mIntervals.begin(); first != mIntervals.end(); ++first)
	{
		for (auto second = std::next(first); second != mIntervals.end() && second->min < first->max; ++second)
		{
			// The same order in every step, so that ReuseImpulses finds the pair again
			size_t a = Min(first->entry, second->entry);
			size_t b = Max(first->entry, second->entry);
			if (mEntries[a].body->shape == RigidBody::Shape::Box && mEntries[b].body->shape == RigidBody::Shape::Sphere)
			{
				std::swap(a, b); // when there is a sphere, it comes first
			}
			const RigidBody& bodyA = *mEntries[a].body;
			const RigidBody& bodyB = *mEntries[b].body;
			const Sphere boundsA = bodyA.GetBoundingSphere();
			const auto boundsContact = Collide(boundsA, bodyB.GetBoundingSphere());
			if (!boundsContact || bodyA.invMass + bodyB.invMass <= 0.0f) continue;

			if (bodyA.shape == RigidBody::Shape::Box)
			{
				addPoints(a, b, Collide(bodyA.GetOBB(), bodyB.GetOBB()));
			}
			else if (bodyB.shape == RigidBody::Shape::Box)
			{
				addSphere(a, b, Collide(boundsA, boundsA.center, bodyB.GetOBB()));
			}
			else
			{
				addSphere(a, b, boundsContact);
			}
		}
	}
}

void RigidBodySolver::AddContact(size_t a, size_t b, const Vector3& point, const Vector3& normal, float depth, float timeStep)
{
	const RigidBody& bodyA = *mEntries[a].body;
	const RigidBody& bodyB = *mEntries[b].body;

	ContactPoint contact;
	contact.a = a;
	contact.b = b;
	contact.armA = point - bodyA.position;
	contact.armB = point - bodyB.position;
	contact.normal = CreateRow(contact, normal);
	const Vector3 tangent = GetPerpendicular(normal);
	contact.tangents = { CreateRow(contact, tangent), CreateRow(contact, Cross(normal, tangent)) };

	// The environment has no values of its own
	const bool isEnvironment = b == 0;
	contact.friction = isEnvironment ? bodyA.friction : std::sqrt(bodyA.friction * bodyB.friction);
	const float bounce = isEnvironment ? bodyA.bounce : Min(bodyA.bounce, bodyB.bounce);
	const float speed = Dot(bodyA.GetVelocityAt(point) - bodyB.GetVelocityAt(point), normal);
	contact.bounceSpeed = speed < -kMinBounceSpeed ? -speed * bounce : 0.0f;
	contact.pushSpeed = Min(Max(depth - kAllowedDepth, 0.0f) * kPushRate / timeStep, kMaxPushSpeed);
	mContacts.push_back(contact);
}

RigidBodySolver::Row RigidBodySolver::CreateRow(const ContactPoint& contact, const Vector3& direction) const
{
	const RigidBody& bodyA = *mEntries[contact.a].body;
	const RigidBody& bodyB = *mEntries[contact.b].body;
	const Vector3 crossA = Cross(contact.armA, direction);
	const Vector3 crossB = Cross(contact.armB, direction);

	Row row;
	row.direction = direction;
	row.angularA = bodyA.ApplyInvInertia(crossA);
	row.angularB = bodyB.ApplyInvInertia(crossB);
	row.mass = 1.0f / (bodyA.invMass + bodyB.invMass + Dot(row.angularA, crossA) + Dot(row.angularB, crossB));
	return row;
}

void RigidBodySolver::ApplyRow(const ContactPoint& contact, Row& row, float impulse)
{
	const float change = impulse - row.impulse;
	row.impulse = impulse;
	RigidBody& bodyA = *mEntries[contact.a].body;
	RigidBody& bodyB = *mEntries[contact.b].body;
	bodyA.linearVelocity += row.direction * (change * bodyA.invMass);
	bodyA.angularVelocity += row.angularA * change;
	bodyB.linearVelocity -= row.direction * (change * bodyB.invMass);
	bodyB.angularVelocity -= row.angularB * change;
}

void RigidBodySolver::ReuseImpulses()
{
	for (ContactPoint& contact : mContacts)
	{
		const std::pair<const RigidBody*, const RigidBody*> bodies{ mEntries[contact.a].body, mEntries[contact.b].body };
		const auto candidates = std::ranges::equal_range(mOldContacts, bodies, {}, GetBodies<OldContact>);
		const OldContact* closest = nullptr;
		float closestDistance = Sqr(kSamePointDistance);
		for (const OldContact& old : candidates)
		{
			const float distance = DistanceSqr(old.armA, contact.armA);
			if (distance < closestDistance && Dot(old.normal, contact.normal.direction) > kSameNormalCosine)
			{
				closestDistance = distance;
				closest = &old;
			}
		}
		if (closest != nullptr)
		{
			ApplyRow(contact, contact.normal, closest->impulses[0]);
			ApplyRow(contact, contact.tangents[0], closest->impulses[1]);
			ApplyRow(contact, contact.tangents[1], closest->impulses[2]);
		}
	}
}

void RigidBodySolver::KeepImpulses()
{
	mOldContacts.clear();
	for (const ContactPoint& contact : mContacts)
	{
		mOldContacts.push_back({ mEntries[contact.a].body, mEntries[contact.b].body, contact.armA, contact.normal.direction,
			{ contact.normal.impulse, contact.tangents[0].impulse, contact.tangents[1].impulse } });
	}
	std::ranges::sort(mOldContacts, {}, GetBodies<OldContact>);
}

void RigidBodySolver::SolveContacts()
{
	const auto getSpeed = [this](const ContactPoint& contact, const Vector3& direction)
	{
		const RigidBody& bodyA = *mEntries[contact.a].body;
		const RigidBody& bodyB = *mEntries[contact.b].body;
		return Dot(bodyA.linearVelocity + Cross(bodyA.angularVelocity, contact.armA) -
			bodyB.linearVelocity - Cross(bodyB.angularVelocity, contact.armB), direction);
	};

	// Each contact changes the velocities that the others see, so some passes are needed to satisfy all of them
	for (int i = 0; i < kIterations; ++i)
	{
		for (ContactPoint& contact : mContacts)
		{
			const float maxFriction = contact.friction * contact.normal.impulse;
			for (Row& tangent : contact.tangents)
			{
				const float impulse = tangent.impulse - (getSpeed(contact, tangent.direction) * tangent.mass);
				ApplyRow(contact, tangent, Clamp(impulse, -maxFriction, maxFriction));
			}

			// A contact can only push
			Row& normal = contact.normal;
			const float impulse = normal.impulse + ((contact.bounceSpeed - getSpeed(contact, normal.direction)) * normal.mass);
			ApplyRow(contact, normal, Max(impulse, 0.0f));

			// The same for the velocities that take the bodies out of each other
			Entry& a = mEntries[contact.a];
			Entry& b = mEntries[contact.b];
			const float pushSpeed = Dot(a.linearPush + Cross(a.angularPush, contact.armA) -
				b.linearPush - Cross(b.angularPush, contact.armB), normal.direction);
			const float push = Max(contact.pushImpulse + ((contact.pushSpeed - pushSpeed) * normal.mass), 0.0f);
			const float change = push - contact.pushImpulse;
			contact.pushImpulse = push;
			a.linearPush += normal.direction * (change * a.body->invMass);
			a.angularPush += normal.angularA * change;
			b.linearPush -= normal.direction * (change * b.body->invMass);
			b.angularPush -= normal.angularB * change;
		}
	}
}

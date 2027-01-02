#include "Precompiled.h"
#include "RigidBodySolver.h"
#include "Collision.h"

#include <tuple>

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

RigidBodySolver::Entry::Entry(RigidBody& body) noexcept
	: linearVelocity(body.linearVelocity)
	, angularVelocity(body.angularVelocity)
	, invMass(body.invMass)
	, body(&body)
	, bounds(body.GetBoundingSphere())
	, invInertia(body.GetInvInertia())
{}

// It is before the functions that use it because it has to be inline in their loops
inline void RigidBodySolver::ApplyRow(Entry& a, Entry* b, Row& row, float impulse) noexcept
{
	const float change = impulse - row.impulse;
	row.impulse = impulse;
	a.linearVelocity += row.direction * (change * a.invMass);
	a.angularVelocity += row.angularA * change;
	if (b != nullptr)
	{
		b->linearVelocity -= row.direction * (change * b->invMass);
		b->angularVelocity -= row.angularB * change;
	}
}

void RigidBodySolver::Step(const Bodies& bodies, const std::vector<Plane>& planes, const std::vector<StaticBox>& boxes, const Vector3& gravity, float timeStep)
{
	mEntries.clear();
	mEntries.emplace_back(mEnvironment);
	for (const auto& body : bodies)
	{
		if (body->invMass > 0.0f)
		{
			body->linearVelocity += gravity * timeStep;
		}
		mEntries.emplace_back(*body);
	}

	FindContacts(planes, boxes, timeStep);
	ReuseImpulses();
	SolveContacts();
	KeepImpulses();

	for (const Entry& entry : mEntries)
	{
		RigidBody& body = *entry.body;
		body.linearVelocity = entry.linearVelocity;
		body.angularVelocity = entry.angularVelocity;
		body.position += (body.linearVelocity + entry.linearPush) * timeStep;
		const Quaternion turn{ (body.angularVelocity + entry.angularPush) * (0.5f * timeStep), 0.0f };
		body.rotation = Normalize(body.rotation + (turn * body.rotation));
	}
}

void RigidBodySolver::FindContacts(const std::vector<Plane>& planes, const std::vector<StaticBox>& boxes, float timeStep)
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
		const Sphere& bounds = mEntries[i].bounds;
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
		for (const StaticBox& box : boxes)
		{
			if (!box.MayTouch(bounds, bounds.center)) continue;
			if (body.shape == RigidBody::Shape::Sphere)
			{
				addSphere(i, 0, Collide(bounds, bounds.center, box.obb));
			}
			else if (Collide(bounds, bounds.center, box.obb))
			{
				addPoints(i, 0, Collide(body.GetOBB(), box.obb));
			}
		}
	}

	// In this order, the bodies that can touch another one come right after it
	std::ranges::sort(mIntervals, {}, &Interval::min);
	for (auto first = mIntervals.begin(); first != mIntervals.end(); ++first)
	{
		for (auto second = std::next(first); second != mIntervals.end() && second->min < first->max; ++second)
		{
			const Sphere& firstBounds = mEntries[first->entry].bounds;
			const Sphere& secondBounds = mEntries[second->entry].bounds;
			if (MagnitudeSqr(firstBounds.center - secondBounds.center) >= Sqr(firstBounds.radius + secondBounds.radius)) continue;

			// The same order in every step, so that ReuseImpulses finds the pair again
			size_t a = Min(first->entry, second->entry);
			size_t b = Max(first->entry, second->entry);
			if (mEntries[a].body->shape == RigidBody::Shape::Box && mEntries[b].body->shape == RigidBody::Shape::Sphere)
			{
				std::swap(a, b); // when there is a sphere, it comes first
			}
			const RigidBody& bodyA = *mEntries[a].body;
			const RigidBody& bodyB = *mEntries[b].body;
			const Sphere& boundsA = mEntries[a].bounds;
			if (bodyA.invMass + bodyB.invMass <= 0.0f) continue;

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
				addSphere(a, b, Collide(boundsA, mEntries[b].bounds));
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
	const Entry& a = mEntries[contact.a];
	const Entry& b = mEntries[contact.b];
	const Vector3 crossA = Cross(contact.armA, direction);
	const Vector3 crossB = Cross(contact.armB, direction);

	Row row;
	row.direction = direction;
	row.angularA = a.invInertia.Apply(crossA);
	row.angularB = b.invInertia.Apply(crossB);
	row.mass = 1.0f / (a.invMass + b.invMass + Dot(row.angularA, crossA) + Dot(row.angularB, crossB));
	return row;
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
			Entry& a = mEntries[contact.a];
			Entry* b = GetMovingB(contact);
			ApplyRow(a, b, contact.normal, closest->impulses[0]);
			ApplyRow(a, b, contact.tangents[0], closest->impulses[1]);
			ApplyRow(a, b, contact.tangents[1], closest->impulses[2]);
		}
	}
}

void RigidBodySolver::KeepImpulses()
{
	mOldContacts.clear();
	for (const ContactPoint& contact : mContacts)
	{
		mOldContacts.push_back({ mEntries[contact.a].body, mEntries[contact.b].body, contact.armA, contact.normal.direction,
			{ contact.normal.impulse, contact.tangents[0].impulse, contact.tangents[1].impulse }, mOldContacts.size() });
	}
	// The contacts of the same bodies stay in the order in which they were found. Otherwise it would depend on where the
	// bodies are in the memory, and so would the contact that ReuseImpulses picks when two of them are equally close.
	std::ranges::sort(mOldContacts, {}, [](const OldContact& contact) { return std::tuple{ contact.a, contact.b, contact.order }; });
}

void RigidBodySolver::SolveContacts()
{
	const auto getSpeed = [](const Entry& a, const Entry* b, const ContactPoint& contact, const Vector3& direction)
	{
		Vector3 velocity = a.linearVelocity + Cross(a.angularVelocity, contact.armA);
		if (b != nullptr)
		{
			velocity = velocity - b->linearVelocity - Cross(b->angularVelocity, contact.armB);
		}
		return Dot(velocity, direction);
	};

	// Each contact changes the velocities that the others see, so some passes are needed to satisfy all of them
	for (int i = 0; i < kIterations; ++i)
	{
		for (ContactPoint& contact : mContacts)
		{
			Entry& a = mEntries[contact.a];
			Entry* b = GetMovingB(contact);
			const float maxFriction = contact.friction * contact.normal.impulse;
			for (Row& tangent : contact.tangents)
			{
				const float impulse = tangent.impulse - (getSpeed(a, b, contact, tangent.direction) * tangent.mass);
				ApplyRow(a, b, tangent, Clamp(impulse, -maxFriction, maxFriction));
			}

			// A contact can only push
			Row& normal = contact.normal;
			const float impulse = normal.impulse + ((contact.bounceSpeed - getSpeed(a, b, contact, normal.direction)) * normal.mass);
			ApplyRow(a, b, normal, Max(impulse, 0.0f));

			// The same for the velocities that take the bodies out of each other
			Vector3 pushVelocity = a.linearPush + Cross(a.angularPush, contact.armA);
			if (b != nullptr)
			{
				pushVelocity = pushVelocity - b->linearPush - Cross(b->angularPush, contact.armB);
			}
			const float pushSpeed = Dot(pushVelocity, normal.direction);
			const float push = Max(contact.pushImpulse + ((contact.pushSpeed - pushSpeed) * normal.mass), 0.0f);
			const float change = push - contact.pushImpulse;
			contact.pushImpulse = push;
			a.linearPush += normal.direction * (change * a.invMass);
			a.angularPush += normal.angularA * change;
			if (b != nullptr)
			{
				b->linearPush -= normal.direction * (change * b->invMass);
				b->angularPush -= normal.angularB * change;
			}
		}
	}
}

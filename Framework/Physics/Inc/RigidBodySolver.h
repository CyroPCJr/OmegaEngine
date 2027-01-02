#pragma once

#include "Collision.h"
#include "RigidBody.h"

namespace Omega::Physics
{
	// Moves the rigid bodies and stops them from entering each other and the planes and boxes of the world
	class RigidBodySolver final
	{
	public:
		using Bodies = std::vector<std::unique_ptr<RigidBody>>;

		void Step(const Bodies& bodies, const std::vector<Math::Plane>& planes, const std::vector<StaticBox>& boxes, const Math::Vector3& gravity, float timeStep);

	private:
		// A body, with what the step needs from it all together in memory
		struct Entry
		{
			explicit Entry(RigidBody& body) noexcept;

			// The velocities return to the body at the end of the step
			Math::Vector3 linearVelocity;
			Math::Vector3 angularVelocity;
			// The velocity that only takes the body out of the others. It is not kept, so it does not add energy.
			Math::Vector3 linearPush = Math::Vector3::Zero;
			Math::Vector3 angularPush = Math::Vector3::Zero;
			float invMass = 0.0f;
			RigidBody* body = nullptr;
			Math::Sphere bounds;
			RigidBody::InvInertia invInertia;
		};

		// The contact of one point, in one direction
		struct Row
		{
			Math::Vector3 direction;
			Math::Vector3 angularA; // change in the angular velocity for each unit of impulse
			Math::Vector3 angularB;
			float mass = 0.0f;
			float impulse = 0.0f;
		};

		struct ContactPoint
		{
			size_t a = 0;
			size_t b = 0;
			Math::Vector3 armA; // from the center of the body to the point
			Math::Vector3 armB;
			Row normal; // points to body a
			std::array<Row, 2> tangents;
			float friction = 0.0f;
			float bounceSpeed = 0.0f;
			float pushSpeed = 0.0f;
			float pushImpulse = 0.0f;
		};

		// What a contact needed in the last step. Starting from there keeps stacks of bodies still.
		struct OldContact
		{
			const RigidBody* a = nullptr; // only to compare, because the body may no longer exist
			const RigidBody* b = nullptr;
			Math::Vector3 armA;
			Math::Vector3 normal;
			std::array<float, 3> impulses{}; // of the normal and of the tangents
			size_t order = 0; // in which it was found
		};

		struct Interval
		{
			float min = 0.0f;
			float max = 0.0f;
			size_t entry = 0;
		};

		// The second body of a contact, or null for the environment, which has no velocity and never gets one
		Entry* GetMovingB(const ContactPoint& contact) noexcept { return contact.b != 0 ? &mEntries[contact.b] : nullptr; }
		void FindContacts(const std::vector<Math::Plane>& planes, const std::vector<StaticBox>& boxes, float timeStep);
		void AddContact(size_t a, size_t b, const Math::Vector3& point, const Math::Vector3& normal, float depth, float timeStep);
		void ReuseImpulses();
		void KeepImpulses();
		void SolveContacts();
		Row CreateRow(const ContactPoint& contact, const Math::Vector3& direction) const;
		static void ApplyRow(Entry& a, Entry* b, Row& row, float impulse) noexcept;

		RigidBody mEnvironment; // has infinite mass and stands for the planes and boxes of the world
		// They are members only to reuse the memory
		std::vector<Entry> mEntries; // the first one is the environment
		std::vector<ContactPoint> mContacts;
		std::vector<Interval> mIntervals;

		std::vector<OldContact> mOldContacts; // sorted by bodies
	};
}

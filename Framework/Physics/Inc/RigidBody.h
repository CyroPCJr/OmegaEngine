#pragma once

#include "Common.h"

namespace Omega::Physics
{
	// A sphere or a box that moves and turns. Unlike the particles, its velocities are per second.
	struct RigidBody final
	{
		enum class Shape
		{
			Sphere,
			Box
		};

		Shape shape = Shape::Sphere;
		float radius = 1.0f; // of a sphere
		Math::Vector3 extend = Math::Vector3::One; // half of the size of a box

		Math::Vector3 position = Math::Vector3::Zero; // of the center of mass
		Math::Quaternion rotation = Math::Quaternion::Identity;
		Math::Vector3 linearVelocity = Math::Vector3::Zero;
		Math::Vector3 angularVelocity = Math::Vector3::Zero; // the axis of the turn times radians per second

		// With zero, nothing changes the velocity of the body, not even gravity. It still moves if it has one.
		float invMass = 0.0f;
		// Around the axes of the body. With zero, collisions do not turn it.
		Math::Vector3 invInertia = Math::Vector3::Zero;

		float bounce = 0.2f;
		float friction = 0.5f;

		// A mass of zero means infinite
		static RigidBody CreateSphere(const Math::Sphere& sphere, float mass) noexcept;
		static RigidBody CreateBox(const Math::OBB& box, float mass) noexcept;

		void ApplyImpulse(const Math::Vector3& impulse) noexcept;
		void ApplyImpulse(const Math::Vector3& impulse, const Math::Vector3& point) noexcept;

		Math::Vector3 GetVelocityAt(const Math::Vector3& point) const noexcept;

		// How hard it is to turn the body around each axis of the world, in its current rotation
		struct InvInertia
		{
			Math::Vector3 right = Math::Vector3::XAxis; // the axes of the body
			Math::Vector3 up = Math::Vector3::YAxis;
			Math::Vector3 forward = Math::Vector3::ZAxis;
			Math::Vector3 values = Math::Vector3::Zero;

			// The change in the angular velocity that this angular impulse causes
			Math::Vector3 Apply(const Math::Vector3& angularImpulse) const noexcept
			{
				return (right * (Dot(right, angularImpulse) * values.x)) +
					(up * (Dot(up, angularImpulse) * values.y)) +
					(forward * (Dot(forward, angularImpulse) * values.z));
			}
		};

		InvInertia GetInvInertia() const noexcept;
		// The same as GetInvInertia().Apply, for when there is only one impulse
		Math::Vector3 ApplyInvInertia(const Math::Vector3& angularImpulse) const noexcept;
		// How much the point moves along the direction, for each unit of impulse in it
		float GetInvMassAt(const Math::Vector3& point, const Math::Vector3& direction) const noexcept;

		Math::Sphere GetBoundingSphere() const noexcept;
		Math::OBB GetOBB() const noexcept { return { rotation, position, extend }; }
	};
}

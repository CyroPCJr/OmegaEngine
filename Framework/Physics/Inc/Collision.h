#pragma once

#include "Common.h"

namespace Omega::Physics
{
	struct Contact
	{
		Math::Vector3 normal = Math::Vector3::YAxis; // unit vector that points to the first shape
		float depth = 0.0f; // how far the first shape has to move along the normal to only touch
	};

	std::optional<Contact> Collide(const Math::Sphere& a, const Math::Sphere& b) noexcept;

	// The space behind the plane is solid, so a sphere that is completely behind it also collides.
	std::optional<Contact> Collide(const Math::Sphere& sphere, const Math::Plane& plane) noexcept;

	// previousCenter is where the sphere was before it moved. It finds the face that the sphere went through,
	// even when the sphere is already on the other side of the box.
	std::optional<Contact> Collide(const Math::Sphere& sphere, const Math::Vector3& previousCenter, const Math::OBB& obb) noexcept;
}

#pragma once

#include "Common.h"

namespace Omega::Physics
{
	struct Contact
	{
		Math::Vector3 normal = Math::Vector3::YAxis; // unit vector that points to the first shape
		float depth = 0.0f; // how far the first shape has to move along the normal to only touch
	};

	struct BoxContact
	{
		// A face cut by the four sides of another one has at most eight corners
		static constexpr size_t MAX_POINTS = 8;

		struct Point
		{
			Math::Vector3 position;
			float depth = 0.0f;
		};

		Math::Vector3 normal = Math::Vector3::YAxis; // unit vector that points to the first box
		std::array<Point, MAX_POINTS> points{};
		size_t count = 0; // zero when the boxes do not touch
	};

	// A box that does not move, with the space around it already computed
	struct StaticBox
	{
		Math::OBB obb;
		Math::AABB bounds;

		explicit StaticBox(const Math::OBB& box) noexcept;

		// False only when Collide finds no contact, which makes it a quick way to skip the boxes that are far
		bool MayTouch(const Math::Sphere& sphere, const Math::Vector3& previousCenter) const noexcept
		{
			const auto isApart = [&sphere](float from, float to, float center, float extend)
			{
				const float reach = extend + sphere.radius;
				return (from - center > reach && to - center > reach) || (from - center < -reach && to - center < -reach);
			};
			return !isApart(previousCenter.x, sphere.center.x, bounds.center.x, bounds.extend.x) &&
				!isApart(previousCenter.y, sphere.center.y, bounds.center.y, bounds.extend.y) &&
				!isApart(previousCenter.z, sphere.center.z, bounds.center.z, bounds.extend.z);
		}
	};

	BoxContact Collide(const Math::OBB& a, const Math::OBB& b) noexcept;
	BoxContact Collide(const Math::OBB& obb, const Math::Plane& plane) noexcept;

	std::optional<Contact> Collide(const Math::Sphere& a, const Math::Sphere& b) noexcept;

	// The space behind the plane is solid, so a sphere that is completely behind it also collides.
	std::optional<Contact> Collide(const Math::Sphere& sphere, const Math::Plane& plane) noexcept;

	// previousCenter is where the sphere was before it moved. It finds the face that the sphere went through,
	// even when the sphere is already on the other side of the box.
	std::optional<Contact> Collide(const Math::Sphere& sphere, const Math::Vector3& previousCenter, const Math::OBB& obb) noexcept;
}

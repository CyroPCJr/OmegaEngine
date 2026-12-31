#include "Precompiled.h"
#include "Collision.h"

using namespace Omega::Math;
using namespace Omega::Physics;

namespace
{
	using Components = std::array<float, 3>;

	struct Face
	{
		size_t axis = 0;
		float sign = 1.0f;
	};

	Components ToLocal(const Vector3& point, const Vector3& center, const std::array<Vector3, 3>& axes) noexcept
	{
		const Vector3 offset = point - center;
		return { Dot(offset, axes[0]), Dot(offset, axes[1]), Dot(offset, axes[2]) };
	}

	bool IsInside(const Components& point, const Components& extend) noexcept
	{
		return Abs(point[0]) <= extend[0] && Abs(point[1]) <= extend[1] && Abs(point[2]) <= extend[2];
	}

	// The face where the segment enters the box. The segment must start outside.
	std::optional<Face> FindEntryFace(const Components& from, const Components& to, const Components& extend) noexcept
	{
		std::optional<Face> face;
		float enter = 0.0f;
		float exit = 1.0f;
		for (size_t i = 0; i < 3; ++i)
		{
			const float move = to[i] - from[i];
			if (move == 0.0f)
			{
				if (Abs(from[i]) > extend[i]) return std::nullopt;
				continue;
			}

			const float sign = move > 0.0f ? -1.0f : 1.0f; // of the first face on the way
			const float first = ((sign * extend[i]) - from[i]) / move;
			const float second = ((-sign * extend[i]) - from[i]) / move;
			if (first >= enter)
			{
				enter = first;
				face = Face{ i, sign };
			}
			exit = Min(exit, second);
			if (enter > exit) return std::nullopt;
		}
		return face;
	}

	Face FindNearestFace(const Components& point, const Components& extend) noexcept
	{
		Face face;
		float nearest = std::numeric_limits<float>::max();
		for (size_t i = 0; i < 3; ++i)
		{
			if (const float distance = extend[i] - Abs(point[i]); distance < nearest)
			{
				nearest = distance;
				face = { i, point[i] >= 0.0f ? 1.0f : -1.0f };
			}
		}
		return face;
	}
}

std::optional<Contact> Omega::Physics::Collide(const Sphere& a, const Sphere& b) noexcept
{
	const Vector3 offset = a.center - b.center;
	const float radius = a.radius + b.radius;
	const float distanceSqr = MagnitudeSqr(offset);
	if (distanceSqr >= Sqr(radius))
	{
		return std::nullopt;
	}
	// Spheres at the same point have no direction between them, so any one separates them
	const float distance = std::sqrt(distanceSqr);
	return Contact{ distance > 0.0f ? offset / distance : Vector3::YAxis, radius - distance };
}

std::optional<Contact> Omega::Physics::Collide(const Sphere& sphere, const Plane& plane) noexcept
{
	const float depth = sphere.radius + plane.d - Dot(sphere.center, plane.n);
	if (depth <= 0.0f)
	{
		return std::nullopt;
	}
	return Contact{ plane.n, depth };
}

std::optional<Contact> Omega::Physics::Collide(const Sphere& sphere, const Vector3& previousCenter, const OBB& obb) noexcept
{
	const Matrix4 rotation = Matrix4::RotationQuaternion(obb.rot);
	const std::array<Vector3, 3> axes{ GetRight(rotation), GetUp(rotation), GetForward(rotation) };
	const Components extend{ obb.extend.x, obb.extend.y, obb.extend.z };
	const Components center = ToLocal(sphere.center, obb.center, axes);
	const Components previous = ToLocal(previousCenter, obb.center, axes);

	std::optional<Face> face;
	if (!IsInside(previous, extend))
	{
		face = FindEntryFace(previous, center, extend);
	}
	if (!face && IsInside(center, extend))
	{
		face = FindNearestFace(center, extend);
	}
	if (face)
	{
		const float distance = (center[face->axis] * face->sign) - extend[face->axis];
		return Contact{ axes[face->axis] * face->sign, sphere.radius - distance };
	}

	// The center is outside, so the contact is with the closest point of the box
	Vector3 closest = obb.center;
	for (size_t i = 0; i < 3; ++i)
	{
		closest += axes[i] * Clamp(center[i], -extend[i], extend[i]);
	}
	const Vector3 offset = sphere.center - closest;
	const float distance = Magnitude(offset);
	if (distance >= sphere.radius || distance <= 0.0f)
	{
		return std::nullopt;
	}
	return Contact{ offset / distance, sphere.radius - distance };
}

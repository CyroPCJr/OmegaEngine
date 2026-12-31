#include "Precompiled.h"
#include "EngineMath.h"

#include <algorithm>
#include <array>
#include <limits>

using namespace Omega::Math;

constexpr Vector2 Vector2::Zero{ 0.0f, 0.0f };
constexpr Vector2 Vector2::One{ 1.0f, 1.0f };
constexpr Vector2 Vector2::XAxis{ 1.0f, 0.0f };
constexpr Vector2 Vector2::YAxis{ 0.0f, 1.0f };

constexpr Vector3 Vector3::Zero{ 0.0f };
constexpr Vector3 Vector3::One{ 1.0f };
constexpr Vector3 Vector3::XAxis{ 1.0f, 0.0f,0.0f };
constexpr Vector3 Vector3::YAxis{ 0.0f, 1.0f,0.0f };
constexpr Vector3 Vector3::ZAxis{ 0.0f, 0.0f,1.0f };

constexpr Matrix3 Matrix3::Identity{ 1.0f, 0.0f, 0.0f,
								 0.0f, 1.0f, 0.0f,
								 0.0f, 0.0f, 1.0f };
constexpr Matrix3 Matrix3::Zero{};

constexpr Matrix4 Matrix4::Identity{ 1.0f, 0.0f, 0.0f, 0.0f,
								 0.0f, 1.0f, 0.0f, 0.0f,
								 0.0f, 0.0f, 1.0f, 0.0f,
								 0.0f, 0.0f, 0.0f, 1.0f };
constexpr Matrix4 Matrix4::Zero{};

constexpr Quaternion Quaternion::Zero{ 0.0f , 0.0f, 0.0f ,0.0f };
constexpr Quaternion Quaternion::Identity{ 0.0f , 0.0f, 0.0f ,1.0f };


Matrix4 Matrix4::RotationAxis(const Vector3& axis, float rad)
{
	const float cos = cosf(rad);
	const float sin = sinf(rad);
	const float oneMinusCos = (1.0f - cos);
	Matrix4 rot = Identity;
	const Vector3 axisNormalied = Normalize(axis);

	rot._11 = (axisNormalied.x * axisNormalied.x) * oneMinusCos + cos;
	rot._12 = (axisNormalied.x * axisNormalied.y) * oneMinusCos + (axisNormalied.z * sin);
	rot._13 = (axisNormalied.x * axisNormalied.z) * oneMinusCos - (axisNormalied.y * sin);

	rot._21 = (axisNormalied.y * axisNormalied.x) * oneMinusCos - (axisNormalied.z * sin);
	rot._22 = (axisNormalied.y * axisNormalied.y) * oneMinusCos + cos;
	rot._23 = (axisNormalied.y * axisNormalied.z) * oneMinusCos + (axisNormalied.x * sin);

	rot._31 = (axisNormalied.z * axisNormalied.x) * oneMinusCos + (axisNormalied.y * sin);
	rot._32 = (axisNormalied.z * axisNormalied.y) * oneMinusCos - (axisNormalied.x * sin);
	rot._33 = (axisNormalied.z * axisNormalied.z) * oneMinusCos + cos;
	return rot;
}

Matrix4 Matrix4::RotationQuaternion(const Quaternion& q) noexcept
{
	return
	{
		1.0f - (2.0f * q.y * q.y) - (2.0f * q.z * q.z),
		(2.0f * q.x * q.y) + (2.0f * q.z * q.w),
		(2.0f * q.x * q.z) - (2.0f * q.y * q.w),
		0.0f,

		(2.0f * q.x * q.y) - (2.0f * q.w * q.z),
		1.0f - (2.0f * q.x * q.x) - (2.0f * q.z * q.z),
		(2.0f * q.y * q.z) + (2.0f * q.w * q.x),
		0.0f,

		(2.0f * q.x * q.z) + (2.0f * q.w * q.y),
		(2.0f * q.y * q.z) - (2.0f * q.w * q.x),
		1.0f - (2.0f * q.x * q.x) - (2.0f * q.y * q.y),
		0.0f,

		0.0f, 0.0f, 0.0f, 1.0f
	};
}

Matrix4 Matrix4::Transform(const Vector3& translation, const Quaternion& rotation, const Vector3& scale) noexcept
{
	Math::Matrix4 transform = Math::Matrix4::RotationQuaternion(rotation);
	// Scaling * Rotation: each row of the rotation is scaled by its own axis
	transform._11 *= scale.x;
	transform._12 *= scale.x;
	transform._13 *= scale.x;
	transform._21 *= scale.y;
	transform._22 *= scale.y;
	transform._23 *= scale.y;
	transform._31 *= scale.z;
	transform._32 *= scale.z;
	transform._33 *= scale.z;
	transform._41 = translation.x;
	transform._42 = translation.y;
	transform._43 = translation.z;
	return transform;
}

Quaternion Quaternion::RotationAxis(const Vector3& axis, float rad)
{
	const float halfAngle = rad * 0.5f;
	const float s = sinf(halfAngle);
	const Vector3 normalize = Normalize(axis);
	return { normalize.x * s, normalize.y * s, normalize.z * s, cosf(halfAngle) };
}

Quaternion Quaternion::RotationMatrix(const Matrix4& m)
{
	/*
	Reference:
	https://www.euclideanspace.com/maths/geometry/rotations/conversions/matrixToQuaternion/index.htm
	*/

	const Matrix4 matrix = Transpose(m);

	const float trace = matrix._11 + matrix._22 + matrix._33;
	if (trace > 0.0f)
	{
		const float s = 0.5f / sqrtf(trace + 1.0f);
		return { (matrix._32 - matrix._23) * s,
				(matrix._13 - matrix._31) * s,
				(matrix._21 - matrix._12) * s,
				0.25f / s };
	}
	else
	{
		if ((matrix._11 > matrix._22) && (matrix._11 > matrix._33))
		{
			const float s = 2.0f * sqrtf(1.0f + matrix._11 - matrix._22 - matrix._33);
			return { 0.25f * s,
					(matrix._12 + matrix._21) / s,
					(matrix._13 + matrix._31) / s,
					(matrix._32 - matrix._23) / s };
		}
		else if (matrix._22 > matrix._33)
		{
			const float s = 2.0f * sqrtf(1.0f + matrix._22 - matrix._11 - matrix._33);
			return { (matrix._12 + matrix._21) / s,
					 0.25f * s,
					(matrix._23 + matrix._32) / s,
					(matrix._13 - matrix._31) / s };
		}
		else
		{
			const float s = 2.0f * sqrtf(1.0f + matrix._33 - matrix._11 - matrix._22);
			return { (matrix._13 + matrix._31) / s,
					 (matrix._23 + matrix._32) / s,
					 0.25f * s,
					(matrix._21 - matrix._12) / s };
		}

	}
}

Quaternion Quaternion::RotationLook(const Vector3& direction, const Vector3& up)
{
	const Vector3 forward = Normalize(direction);
	const Vector3 orth = Normalize(Cross(up, forward)); // real up
	const Vector3 right = Cross(forward, orth);
	const Matrix4 m
	{
		orth.x,	orth.y, orth.z, 0.0f,
		right.x, right.y, right.z, 0.0f,
		forward.x, forward.y, forward.z, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f
	};
	return RotationMatrix(m);
}

Quaternion Quaternion::RotationFromTo(const Vector3& from, const Vector3& to)
{
	const Vector3 localFrom = Normalize(from);
	const Vector3 localTo = Normalize(to);

	const float cosTheta = Dot(localFrom, localTo);
	Vector3 rotationAxis;
	if (cosTheta >= 1.0f) // If dot == 1, vectors are the same
	{
		return Quaternion::Identity;
	}
	else if (cosTheta < -1.0f + 0.001f)
	{
		// special case when vectors in opposite directions:
		// there is no "ideal" rotation axis
		// So guess one; any will do as long as it's perpendicular to start
		rotationAxis = Cross(Vector3::ZAxis, localFrom);

		if (Magnitude(rotationAxis) < 0.01f)
		{
			// bad luck, they were parallel, try again!
			rotationAxis = Cross(Vector3::XAxis, localFrom);
		}
		rotationAxis = Normalize(rotationAxis);
		return Quaternion::RotationAxis(rotationAxis, Constants::Pi);
	}

	rotationAxis = Cross(localFrom, localTo);

	const float s = sqrtf((1.0f + cosTheta) * 2.0f);
	const float invs = 1.0f / s;

	return { rotationAxis.x * invs,
			rotationAxis.y * invs,
			rotationAxis.z * invs,
			s * 0.5f };
}

Quaternion Omega::Math::SlerpUnclamped(const Quaternion& from, const Quaternion& to, float time)
{
	float n1 = 0.0f;
	float n2 = 0.0f;
	float n3 = Dot(from, to);
	bool flag = false;

	if (n3 < 0.f)
	{
		flag = true;
		n3 = -n3;
	}

	if (n3 > 0.999999f)
	{
		n2 = 1.f - time;
		n1 = flag ? -time : time;
	}
	else
	{
		const float n4 = acosf(n3);
		const float n5 = 1.f / sinf(n4);
		n2 = sinf((1.f - time) * n4) * n5;
		n1 = flag ? -sinf(time * n4) * n5 : sinf(time * n4) * n5;
	}
	const Quaternion q = (from * n2) + (to * n1);
	return Normalize(q);
}


Quaternion Omega::Math::Slerp(const Quaternion& from, const Quaternion& to, float time)
{
	///*
	////	Reference:
	////	https://www.euclideanspace.com/maths/algebra/realNormedAlgebra/quaternions/slerp/index.htm
	////	*/
	//float angle = Dot(from, to);

	///* If the dot product is negative, slerp won't take
	// the shorter path. Note that v1 and -v1 are equivalent when
	// the negation is applied to all four components. Fix by
	// reversing one quaternion.*/
	//if (angle < 0.0f)
	//{
	//	to = -to;
	//	angle = -angle;
	//}
	//else if (angle > 0.9995f)
	//{
	//	// bck
	//	//return Normalize(Lerp(from, to, time));
	//	return Lerp(from, to, time);
	//}

	//// Since dot is in range [0, angleThreshold], acos is safe
	//const float theta = acosf(angle);        // theta_0 = angle between input vectors
	//const float inverseSinTheta = 1.0f / sinf(theta);
	//const float scale = sinf(theta * (1.0f - time)) * inverseSinTheta;
	//const float inverseScale = sinf(theta * time) * inverseSinTheta;
	//return (from * scale) + (to * inverseScale);

	if (time < 0.f) return Normalize(from);
	else if (time > 1.f) return Normalize(to);
	return SlerpUnclamped(from, to, time);
}

bool Omega::Math::Intersect(const Ray& ray, const Plane& plane, float& distance)
{
	const float orgDotN = Dot(ray.origin, plane.n);
	const float dirDotN = Dot(ray.direction, plane.n);

	// Check if ray is parallel to the plane
	
	if (Abs(dirDotN) < Constants::Epsilon) //0.0001f
	{
		if (Abs(orgDotN - plane.d) < Constants::Epsilon)
		{
			distance = 0.0f;
			return true;
		}
		else
		{
			return false;
		}
	}

	// Compute distance
	distance = (plane.d - orgDotN) / dirDotN;
	return true;

}

Frustum Frustum::FromViewProjection(const Matrix4& m)
{
	// A point is inside when -w <= x <= w, -w <= y <= w and 0 <= z <= w, after the matrix.
	// Each of them is a sum of columns of the matrix.
	const auto createPlane = [](float x, float y, float z, float w)
	{
		const Vector3 normal{ x, y, z };
		const float length = Magnitude(normal);
		OMEGAASSERT(length > 0.0f, "[Frustum] Invalid matrix.");
		const float scale = length > 0.0f ? 1.0f / length : 0.0f;
		return Plane{ normal * scale, -w * scale };
	};
	return { {
		createPlane(m._14 + m._11, m._24 + m._21, m._34 + m._31, m._44 + m._41),
		createPlane(m._14 - m._11, m._24 - m._21, m._34 - m._31, m._44 - m._41),
		createPlane(m._14 + m._12, m._24 + m._22, m._34 + m._32, m._44 + m._42),
		createPlane(m._14 - m._12, m._24 - m._22, m._34 - m._32, m._44 - m._42),
		createPlane(m._13, m._23, m._33, m._43),
		createPlane(m._14 - m._13, m._24 - m._23, m._34 - m._33, m._44 - m._43)
	} };
}

AABB Omega::Math::TransformBox(const AABB& aabb, const Matrix4& m)
{
	const Vector3& e = aabb.extend;
	return
	{
		TransformCoord(aabb.center, m),
		{
			Abs(m._11) * e.x + Abs(m._21) * e.y + Abs(m._31) * e.z,
			Abs(m._12) * e.x + Abs(m._22) * e.y + Abs(m._32) * e.z,
			Abs(m._13) * e.x + Abs(m._23) * e.y + Abs(m._33) * e.z
		}
	};
}

bool Omega::Math::Intersect(const Frustum& frustum, const Sphere& sphere)
{
	return std::ranges::all_of(frustum.planes, [&](const Plane& plane)
	{
		return Dot(plane.n, sphere.center) - plane.d >= -sphere.radius;
	});
}

bool Omega::Math::Intersect(const Frustum& frustum, const AABB& aabb)
{
	return std::ranges::all_of(frustum.planes, [&](const Plane& plane)
	{
		// How far the box goes from its center in the direction of the plane
		const float reach = Dot({ Abs(plane.n.x), Abs(plane.n.y), Abs(plane.n.z) }, aabb.extend);
		return Dot(plane.n, aabb.center) - plane.d >= -reach;
	});
}

bool Omega::Math::IsContained(const Vector3& point, const AABB& aabb)
{
	const auto min = aabb.Min();
	const auto max = aabb.Max();
	if ((point.x < min.x) || (point.x > max.x) ||
		(point.y < min.y) || (point.y > max.y) ||
		(point.z < min.z) || (point.z > max.z))
	{
		return false;
	}
	return true;
}

bool Omega::Math::IsContained(const Vector3& point, const OBB& obb)
{
	// Compute the world-to-local matrices
	//const Math::Matrix4 toLocal = WorldToLocalMatrix(obb.center, obb.rot, obb.extend);

	// Compute the world-to-local matrices
	const Math::Matrix4 matTrans = Math::Matrix4::Translation(obb.center);
	const Math::Matrix4 matRotation = Math::Matrix4::RotationQuaternion(obb.rot);
	Math::Matrix4 matScale = Math::Matrix4::Scaling(obb.extend);
	const Math::Matrix4 toWorld = matScale * matRotation * matTrans;
	const Math::Matrix4 toLocal = Inverse(toWorld);

	// Transform the point into the OBB's local space
	const Vector3 localPoint = TransformCoord(point, toLocal);

	// Test against local AABB
	return IsContained(localPoint, AABB{ Vector3::Zero, Vector3::One });
}

namespace
{
	std::array<Vector3, 3> GetAxes(const OBB& obb)
	{
		const Matrix4 rotation = Matrix4::RotationQuaternion(obb.rot);
		return { GetRight(rotation), GetUp(rotation), GetForward(rotation) };
	}

	// A point or a direction, seen from the axes of a box
	Vector3 ToAxes(const Vector3& v, const std::array<Vector3, 3>& axes)
	{
		return { Dot(v, axes[0]), Dot(v, axes[1]), Dot(v, axes[2]) };
	}
}

bool Omega::Math::Intersect(const Ray& ray, const AABB& aabb, float& distance)
{
	const Vector3 origin = ray.origin - aabb.center;
	const std::array origins{ origin.x, origin.y, origin.z };
	const std::array directions{ ray.direction.x, ray.direction.y, ray.direction.z };
	const std::array extends{ aabb.extend.x, aabb.extend.y, aabb.extend.z };

	// The ray is inside the box while it is between the two sides of every axis
	float enter = 0.0f;
	float leave = std::numeric_limits<float>::max();
	for (size_t i = 0; i < origins.size(); ++i)
	{
		if (directions[i] == 0.0f)
		{
			if (Abs(origins[i]) > extends[i])
			{
				return false;
			}
			continue;
		}
		const float a = (-extends[i] - origins[i]) / directions[i];
		const float b = (extends[i] - origins[i]) / directions[i];
		enter = Max(enter, Min(a, b));
		leave = Min(leave, Max(a, b));
	}
	if (enter > leave)
	{
		return false;
	}
	distance = enter;
	return true;
}

bool Omega::Math::Intersect(const Ray& ray, const OBB& obb, float& distance)
{
	const auto axes = GetAxes(obb);
	const Ray localRay{ ToAxes(ray.origin - obb.center, axes), ToAxes(ray.direction, axes) };
	return Intersect(localRay, AABB{ Vector3::Zero, obb.extend }, distance);
}

bool Omega::Math::Intersect(const Ray& ray, const Sphere& sphere, float& distance)
{
	const Vector3 toCenter = sphere.center - ray.origin;
	const float radiusSqr = Sqr(sphere.radius);
	if (MagnitudeSqr(toCenter) <= radiusSqr)
	{
		distance = 0.0f;
		return true;
	}

	const float directionSqr = MagnitudeSqr(ray.direction);
	const float along = Dot(toCenter, ray.direction);
	if (directionSqr == 0.0f || along <= 0.0f)
	{
		return false; // no direction, or the sphere is behind
	}

	// From the center to the closest point of the ray
	const float closest = along / directionSqr;
	const float gapSqr = MagnitudeSqr(toCenter - ray.direction * closest);
	if (gapSqr > radiusSqr)
	{
		return false;
	}
	distance = Max(closest - std::sqrt((radiusSqr - gapSqr) / directionSqr), 0.0f);
	return true;
}

bool Omega::Math::Intersect(const Sphere& s0, const Sphere& s1)
{
	return DistanceSqr(s0.center, s1.center) <= Sqr(s0.radius + s1.radius);
}

bool Omega::Math::Intersect(const Sphere& sphere, const AABB& aabb)
{
	const Vector3 center = sphere.center - aabb.center;
	const Vector3& e = aabb.extend;
	const Vector3 closest{ Clamp(center.x, -e.x, e.x), Clamp(center.y, -e.y, e.y), Clamp(center.z, -e.z, e.z) };
	return DistanceSqr(center, closest) <= Sqr(sphere.radius);
}

bool Omega::Math::Intersect(const Sphere& sphere, const OBB& obb)
{
	const Vector3 center = ToAxes(sphere.center - obb.center, GetAxes(obb));
	return Intersect(Sphere{ center, sphere.radius }, AABB{ Vector3::Zero, obb.extend });
}

bool Omega::Math::Intersect(const AABB& b0, const AABB& b1)
{
	const Vector3 offset = b1.center - b0.center;
	const Vector3 reach = b0.extend + b1.extend;
	return Abs(offset.x) <= reach.x && Abs(offset.y) <= reach.y && Abs(offset.z) <= reach.z;
}

bool Omega::Math::Intersect(const AABB& aabb, const OBB& obb)
{
	return Intersect(OBB{ Quaternion::Identity, aabb.center, aabb.extend }, obb);
}

bool Omega::Math::Intersect(const OBB& b0, const OBB& b1)
{
	const auto axes0 = GetAxes(b0);
	const auto axes1 = GetAxes(b1);
	const Vector3 offset = b1.center - b0.center;

	// The boxes are apart when there is a gap between their shadows on some axis
	const auto hasGap = [&](const Vector3& axis)
	{
		const auto getReach = [&axis](const std::array<Vector3, 3>& axes, const Vector3& extend)
		{
			return Abs(Dot(axes[0], axis)) * extend.x + Abs(Dot(axes[1], axis)) * extend.y + Abs(Dot(axes[2], axis)) * extend.z;
		};
		return Abs(Dot(offset, axis)) > getReach(axes0, b0.extend) + getReach(axes1, b1.extend);
	};

	// It is enough to check the sides of the two boxes and the directions between their edges
	if (std::ranges::any_of(axes0, hasGap) || std::ranges::any_of(axes1, hasGap))
	{
		return false;
	}
	for (const Vector3& axis0 : axes0)
	{
		for (const Vector3& axis1 : axes1)
		{
			// Parallel edges give no direction, and the sides already cover that case
			constexpr float minLengthSqr = 1e-6f;
			const Vector3 axis = Cross(axis0, axis1);
			if (MagnitudeSqr(axis) > minLengthSqr && hasGap(axis))
			{
				return false;
			}
		}
	}
	return true;
}

bool Omega::Math::GetContactPoint(const Ray& ray, const OBB& obb, Vector3& point, Vector3& normal)
{
	// Compute the local-to-world/world-to-local matrices
	// Compute the local-to-world/world-to-local matrices
	const Matrix4 matTrans = Matrix4::Translation(obb.center);
	Matrix4 matRot = Matrix4::RotationQuaternion(obb.rot);
	const Matrix4 matWorld = matRot * matTrans;
	const Matrix4 matWorldInv = Inverse(matWorld);

	//const Math::Matrix4 toLocal = WorldToLocalMatrix(obb.center, obb.rot);

	// Transform the ray into the OBB's local space
	const Vector3 org = TransformCoord(ray.origin, matWorldInv);
	const Vector3 dir = TransformNormal(ray.direction, matWorldInv);
	const Ray localRay{ org, dir };

	std::vector<Plane> planes = {
		{Vector3{ 0.0f, 0.0f, -1.0f }, obb.extend.z},
		{Vector3{ 0.0f, 0.0f, 1.0f }, obb.extend.z},
		{Vector3{ 0.0f, -1.0f, 0.0f }, obb.extend.y},
		{Vector3{ 0.0f, 1.0f, 0.0f }, obb.extend.y},
		{Vector3{ -1.0f, 0.0f, 0.0f }, obb.extend.x},
		{Vector3{ 1.0f, 0.0f, 0.0f }, obb.extend.x}
	};


	uint32_t numIntersections = 0;
	for (const Plane& plane : planes)
	{
		if (const float d = Dot(org, plane.n);
			d > plane.d)
		{
			float distance = 0.0f;
			if (Intersect(localRay, plane, distance) && distance >= 0.0f)
			{
				Vector3 pt = org + (dir * distance);
				if (Abs(pt.x) <= obb.extend.x + 0.01f &&
					Abs(pt.y) <= obb.extend.y + 0.01f &&
					Abs(pt.z) <= obb.extend.z + 0.01f)
				{
					point = pt;
					normal = plane.n;
					++numIntersections;
				}
			}
		}
	}

	if (numIntersections == 0)
	{
		return false;
	}

	point = TransformCoord(point, matWorld);
	normal = TransformNormal(normal, matWorld);
	return true;

}

bool Omega::Math::PointInRect(const Vector2& point, const Rect& rect) noexcept
{
	return !(point.x < rect.left || point.x > rect.right || point.y < rect.top || point.y > rect.bottom);
}

bool Omega::Math::PointInCircle(const Vector2& point, const Circle& circle)
{
	const float distance = DistanceSqr(point, circle.center);
	return distance < circle.radius * circle.radius;
}

bool Omega::Math::Intersect(const LineSegment& a, const LineSegment& b) noexcept
{
	float ua = ((a.to.x - a.from.x) * (b.from.y - a.from.y)) - ((a.to.y - a.from.y) * (b.from.x - a.from.x));
	float ub = ((b.to.x - b.from.x) * (b.from.y - a.from.y)) - ((b.to.y - b.from.y) * (b.from.x - a.from.x));
	const float denom = ((a.to.y - a.from.y) * (b.to.x - b.from.x)) - ((a.to.x - a.from.x) * (b.to.y - b.from.y));

	// First check for special cases
	if (denom == 0.0f)
	{
		if (ua == 0.0f && ub == 0.0f)
		{
			// The line segments are the same
			return true;
		}
		else
		{
			// The line segments are parallel
			return false;
		}
	}

	ua /= denom;
	ub /= denom;

	if (ua < 0.0f || ua > 1.0f || ub < 0.0f || ub > 1.0f)
	{
		return false;
	}

	return true;
}
bool Omega::Math::Intersect(const LineSegment& a, const LineSegment& b, Vector2& intersectPoint)
{
	float ua = ((a.to.x - a.from.x) * (b.from.y - a.from.y)) - ((a.to.y - a.from.y) * (b.from.x - a.from.x));
	float ub = ((b.to.x - b.from.x) * (b.from.y - a.from.y)) - ((b.to.y - b.from.y) * (b.from.x - a.from.x));
	const float denom = ((a.to.y - a.from.y) * (b.to.x - b.from.x)) - ((a.to.x - a.from.x) * (b.to.y - b.from.y));

	// First check for special cases
	if (denom == 0.0f)
	{
		if (ua == 0.0f && ub == 0.0f)
		{
			// The line segments are the same
			return true;
		}
		else
		{
			// The line segments are parallel
			return false;
		}
	}

	ua /= denom;
	ub /= denom;

	if (ua < 0.0f || ua > 1.0f || ub < 0.0f || ub > 1.0f)
	{
		return false;
	}
	intersectPoint = b.from + (b.from - b.to) * -ua;
	return true;
}

bool Omega::Math::Intersect(const Vector2& a, const Vector2& b, const Vector2& c, const Vector2& d, float& dist, Vector2& point)
{
	const float rTop = (a.y - c.y) * (d.x - c.x) - (a.x - c.x) * (d.y - c.y);
	const float rBot = (b.x - a.x) * (d.y - c.y) - (b.y - a.y) * (d.x - c.x);

	const float sTop = (a.y - c.y) * (b.x - a.x) - (a.x - c.x) * (b.y - a.y);
	const float sBot = (b.x - a.x) * (d.y - c.y) - (b.y - a.y) * (d.x - c.x);

	if ((rBot == 0.0f) || (sBot == 0.0f))
	{
		//lines are parallel
		return false;
	}

	const float r = rTop / rBot;
	const float s = sTop / sBot;

	if ((r > 0.0f) && (r < 1.0f) && (s > 0.0f) && (s < 1.0f))
	{
		dist = Distance(a, b) * r;
		point = a + r * (b - a);
		return true;
	}

	dist = 0.0f;
	return false;
}

bool Omega::Math::Intersect(const Circle& c0, const Circle& c1)
{
	const float combinedRadius = c0.radius + c1.radius;
	const float distanceSquared = DistanceSqr(c0.center, c1.center);
	return distanceSquared < combinedRadius * combinedRadius;
}

bool Omega::Math::Intersect(const Rect& r0, const Rect& r1) noexcept
{
	return !(r0.right < r1.left || r0.left > r1.right || r0.bottom < r1.top || r0.top > r1.bottom);
}

bool Omega::Math::Intersect(const Circle& c, const LineSegment& l, Vector2* closestPoint)
{
	const Vector2 startToCenter = c.center - l.from;
	const Vector2 startToEnd = l.to - l.from;
	const float len = Magnitude(startToEnd);
	const Vector2 dir = startToEnd / len;

	// Find the closest point to the line segment
	Vector2 point;
	if (const float projection = Dot(startToCenter, dir);
		projection > len)
	{
		point = l.to;
	}
	else if (projection < 0.0f)
	{
		point = l.from;
	}
	else
	{
		point = l.from + (dir * projection);
	}

	// Check if the closest point is within the circle
	if (!PointInCircle(point, c))
	{
		return false;
	}

	if (closestPoint)
	{
		*closestPoint = point;
	}

	return true;
}

bool Omega::Math::Intersect(const LineSegment& l, const Circle& c)
{
	return Intersect(c, l);
}

bool Omega::Math::Intersect(const Circle& c, const Rect& r)
{
	return Intersect(r, c);
}

bool Omega::Math::Intersect(const Rect& r, const Circle& c)
{
	Vector2 closestPoint;
	closestPoint.x = Clamp(c.center.x, r.left, r.right);
	closestPoint.y = Clamp(c.center.y, r.top, r.bottom);

	const float distance = Distance(closestPoint, c.center);
	return !(distance > c.radius);
}

bool Omega::Math::Intersect(const LineSegment& line, const Vector2& point)
{
	const float cross = (line.from.x - line.to.x) * (point.y - line.to.y) - (point.x - line.to.x) * (line.from.y - line.to.y);

	// Check if the point lies on the line defined by line
	return Abs(cross) < Constants::Epsilon &&
		point.x >= Min(line.from.x, line.to.x) &&
		point.x <= Max(line.from.x, line.to.x) &&
		point.y >= Min(line.from.y, line.to.y) &&
		point.y <= Max(line.from.y, line.to.y); // Adjust epsilon for comparison precision
}
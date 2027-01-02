#include "Precompiled.h"
#include "Collision.h"

using namespace Omega::Math;
using namespace Omega::Physics;

namespace
{
	using Components = std::array<float, 3>;

	struct Box
	{
		Vector3 center;
		std::array<Vector3, 3> axes;
		Components extend{};

		explicit Box(const OBB& obb) noexcept
			: center(obb.center)
			, extend{ obb.extend.x, obb.extend.y, obb.extend.z }
		{
			const Matrix4 rotation = Matrix4::RotationQuaternion(obb.rot);
			axes = { GetRight(rotation), GetUp(rotation), GetForward(rotation) };
		}

		// Half of the size of the box along the direction
		float GetExtendAlong(const Vector3& direction) const noexcept
		{
			return (extend[0] * Abs(Dot(axes[0], direction))) +
				(extend[1] * Abs(Dot(axes[1], direction))) +
				(extend[2] * Abs(Dot(axes[2], direction)));
		}

		// The corner that is farthest in the direction
		Vector3 GetCorner(const Vector3& direction) const noexcept
		{
			Vector3 corner = center;
			for (size_t i = 0; i < 3; ++i)
			{
				corner += axes[i] * (Dot(axes[i], direction) >= 0.0f ? extend[i] : -extend[i]);
			}
			return corner;
		}
	};

	// The polygon of a contact while the sides of the other face cut it
	struct Polygon
	{
		std::array<Vector3, BoxContact::MAX_POINTS> points;
		size_t count = 0;

		void Add(const Vector3& point) noexcept
		{
			if (count < points.size())
			{
				points[count++] = point;
			}
		}
	};

	// Keeps the part of the polygon behind the plane
	Polygon Clip(const Polygon& polygon, const Vector3& normal, float limit) noexcept
	{
		Polygon result;
		for (size_t i = 0; i < polygon.count; ++i)
		{
			const Vector3& from = polygon.points[i];
			const Vector3& to = polygon.points[(i + 1) % polygon.count];
			const float distanceFrom = Dot(from, normal) - limit;
			const float distanceTo = Dot(to, normal) - limit;
			if (distanceFrom <= 0.0f)
			{
				result.Add(from);
			}
			if ((distanceFrom < 0.0f && distanceTo > 0.0f) || (distanceFrom > 0.0f && distanceTo < 0.0f))
			{
				result.Add(from + ((to - from) * (distanceFrom / (distanceFrom - distanceTo))));
			}
		}
		return result;
	}

	// The normal leaves the face of the reference box and points to the other one
	void AddFacePoints(const Box& reference, size_t axis, const Vector3& normal, const Box& other, BoxContact& contact) noexcept
	{
		// The face of the other box that looks most at the reference face
		size_t otherAxis = 0;
		for (size_t i = 1; i < 3; ++i)
		{
			if (Abs(Dot(other.axes[i], normal)) > Abs(Dot(other.axes[otherAxis], normal)))
			{
				otherAxis = i;
			}
		}
		const float side = Dot(other.axes[otherAxis], normal) > 0.0f ? -1.0f : 1.0f;
		const size_t u = (otherAxis + 1) % 3;
		const size_t v = (otherAxis + 2) % 3;
		const Vector3 faceCenter = other.center + (other.axes[otherAxis] * (side * other.extend[otherAxis]));
		const Vector3 edgeU = other.axes[u] * other.extend[u];
		const Vector3 edgeV = other.axes[v] * other.extend[v];

		Polygon polygon;
		polygon.Add(faceCenter + edgeU + edgeV);
		polygon.Add(faceCenter - edgeU + edgeV);
		polygon.Add(faceCenter - edgeU - edgeV);
		polygon.Add(faceCenter + edgeU - edgeV);
		for (size_t i = 1; i < 3; ++i)
		{
			const size_t sideAxis = (axis + i) % 3;
			const Vector3& direction = reference.axes[sideAxis];
			const float center = Dot(reference.center, direction);
			polygon = Clip(polygon, direction, center + reference.extend[sideAxis]);
			polygon = Clip(polygon, -direction, reference.extend[sideAxis] - center);
		}

		const float limit = Dot(reference.center, normal) + reference.extend[axis];
		for (size_t i = 0; i < polygon.count; ++i)
		{
			if (const float depth = limit - Dot(polygon.points[i], normal); depth > 0.0f)
			{
				contact.points[contact.count++] = { polygon.points[i], depth };
			}
		}
	}

	// The normal points to box a. The edges are parallel to these axes of the boxes, but not to each other.
	Vector3 FindEdgePoint(const Box& a, size_t axisA, const Box& b, size_t axisB, const Vector3& normal) noexcept
	{
		// Any corner of the edge is enough, because the closest points are on the lines
		const Vector3 pointA = a.GetCorner(-normal);
		const Vector3 pointB = b.GetCorner(normal);
		const Vector3& directionA = a.axes[axisA];
		const Vector3& directionB = b.axes[axisB];
		const Vector3 offset = pointA - pointB;
		const float cosine = Dot(directionA, directionB);
		const float projectionA = Dot(directionA, offset);
		const float projectionB = Dot(directionB, offset);
		const float divisor = 1.0f - Sqr(cosine);
		const Vector3 closestA = pointA + (directionA * (((cosine * projectionB) - projectionA) / divisor));
		const Vector3 closestB = pointB + (directionB * ((projectionB - (cosine * projectionA)) / divisor));
		return (closestA + closestB) * 0.5f;
	}

	struct Face
	{
		size_t axis = 0;
		float sign = 1.0f;
	};

	Components ToLocal(const Vector3& point, const Box& box) noexcept
	{
		const Vector3 offset = point - box.center;
		return { Dot(offset, box.axes[0]), Dot(offset, box.axes[1]), Dot(offset, box.axes[2]) };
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

StaticBox::StaticBox(const OBB& box) noexcept
	: obb(box)
{
	bounds = TransformBox({ Vector3::Zero, box.extend }, Matrix4::RotationQuaternion(box.rot));
	bounds.center = box.center;
	// A little larger, because Collide rounds its numbers in another way
	bounds.extend += (bounds.extend * 0.001f) + Vector3(0.001f + (Magnitude(box.center) * 0.00001f));
}

BoxContact Omega::Physics::Collide(const OBB& obbA, const OBB& obbB) noexcept
{
	// Two boxes are apart when there is a direction in which they do not overlap. It is enough to try
	// the normals of the faces and the directions perpendicular to one edge of each box.
	const Box a(obbA);
	const Box b(obbB);
	const Vector3 offset = a.center - b.center;
	const auto getDepth = [&](const Vector3& direction)
	{
		return a.GetExtendAlong(direction) + b.GetExtendAlong(direction) - Abs(Dot(offset, direction));
	};

	// The best direction has the smallest depth. Faces have a small advantage over edges, and the ones of box a over
	// the ones of box b, so that boxes at rest do not alternate between directions that are almost equal.
	constexpr float kAdvantage = 0.95f;
	constexpr float kParallel = 0.001f;
	float bestDepth = std::numeric_limits<float>::max();
	float edgeDepth = std::numeric_limits<float>::max();
	Vector3 normal;
	Vector3 edgeNormal;
	size_t bestAxis = 0;
	bool isFaceOfA = true;
	size_t edgeA = 0;
	size_t edgeB = 0;
	for (size_t i = 0; i < 6; ++i)
	{
		const Vector3& direction = i < 3 ? a.axes[i] : b.axes[i - 3];
		const float depth = getDepth(direction);
		if (depth <= 0.0f) return {};
		if (depth < bestDepth * (i < 3 ? 1.0f : kAdvantage))
		{
			bestDepth = depth;
			normal = direction;
			bestAxis = i % 3;
			isFaceOfA = i < 3;
		}
	}
	for (size_t i = 0; i < 3; ++i)
	{
		for (size_t j = 0; j < 3; ++j)
		{
			const Vector3 cross = Cross(a.axes[i], b.axes[j]);
			const float length = Magnitude(cross);
			if (length < kParallel) continue; // the faces already cover parallel edges
			const Vector3 direction = cross / length;
			const float depth = getDepth(direction);
			if (depth <= 0.0f) return {};
			if (depth < edgeDepth)
			{
				edgeDepth = depth;
				edgeNormal = direction;
				edgeA = i;
				edgeB = j;
			}
		}
	}

	const bool isEdge = edgeDepth < bestDepth * kAdvantage;
	BoxContact contact;
	contact.normal = isEdge ? edgeNormal : normal;
	if (Dot(offset, contact.normal) < 0.0f)
	{
		contact.normal = -contact.normal;
	}
	if (isEdge)
	{
		contact.points[contact.count++] = { FindEdgePoint(a, edgeA, b, edgeB, contact.normal), edgeDepth };
	}
	else if (isFaceOfA)
	{
		AddFacePoints(a, bestAxis, -contact.normal, b, contact);
	}
	else
	{
		AddFacePoints(b, bestAxis, contact.normal, a, contact);
	}
	return contact;
}

BoxContact Omega::Physics::Collide(const OBB& obb, const Plane& plane) noexcept
{
	const Box box(obb);
	BoxContact contact;
	contact.normal = plane.n;
	for (size_t i = 0; i < BoxContact::MAX_POINTS; ++i)
	{
		const Vector3 corner = box.center +
			(box.axes[0] * ((i & 1) != 0 ? box.extend[0] : -box.extend[0])) +
			(box.axes[1] * ((i & 2) != 0 ? box.extend[1] : -box.extend[1])) +
			(box.axes[2] * ((i & 4) != 0 ? box.extend[2] : -box.extend[2]));
		if (const float depth = plane.d - Dot(corner, plane.n); depth > 0.0f)
		{
			contact.points[contact.count++] = { corner, depth };
		}
	}
	return contact;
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
	const Box box(obb);
	const auto& axes = box.axes;
	const auto& extend = box.extend;
	const Components center = ToLocal(sphere.center, box);
	const Components previous = ToLocal(previousCenter, box);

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

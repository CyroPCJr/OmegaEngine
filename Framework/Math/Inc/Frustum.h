#pragma once

#include <array>

namespace Omega::Math
{
	// What a camera sees, between six planes. The normals are unit vectors and point to the inside.
	struct Frustum
	{
		std::array<Plane, 6> planes; // left, right, bottom, top, near and far

		// The view matrix times the projection matrix, which can be perspective or orthographic
		static Frustum FromViewProjection(const Matrix4& viewProjection);
	};
}

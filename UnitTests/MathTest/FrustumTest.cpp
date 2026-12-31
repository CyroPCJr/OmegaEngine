#include "pch.h"
#include <gtest/gtest.h>

using namespace Omega::Math;

namespace MathTest
{
	namespace
	{
		// Looks at +Z from the origin, with 90 degrees in both directions, from z = 1 to z = 11
		Frustum CreatePerspective()
		{
			constexpr float depth = 11.0f / 10.0f;
			return Frustum::FromViewProjection({
				1.0f, 0.0f, 0.0f, 0.0f,
				0.0f, 1.0f, 0.0f, 0.0f,
				0.0f, 0.0f, depth, 1.0f,
				0.0f, 0.0f, -depth, 0.0f });
		}
	}

	TEST(FrustumTest, SeesBoxesInside)
	{
		const Frustum frustum = CreatePerspective();
		EXPECT_TRUE(Intersect(frustum, AABB{ { 0.0f, 0.0f, 5.0f }, Vector3{ 1.0f } }));
		EXPECT_TRUE(Intersect(frustum, AABB{ { 0.0f, 0.0f, 0.0f }, Vector3{ 100.0f } })); // around the camera
	}

	TEST(FrustumTest, EachPlaneHidesWhatIsBehindIt)
	{
		const Frustum frustum = CreatePerspective();
		// At z = 5, the planes of the sides are at 5. A box of half size 1 touches them until 7, because its far
		// side is at z = 6.
		for (const float sign : { -1.0f, 1.0f })
		{
			EXPECT_TRUE(Intersect(frustum, AABB{ { sign * 6.9f, 0.0f, 5.0f }, Vector3{ 1.0f } }));
			EXPECT_FALSE(Intersect(frustum, AABB{ { sign * 7.1f, 0.0f, 5.0f }, Vector3{ 1.0f } }));
			EXPECT_TRUE(Intersect(frustum, AABB{ { 0.0f, sign * 6.9f, 5.0f }, Vector3{ 1.0f } }));
			EXPECT_FALSE(Intersect(frustum, AABB{ { 0.0f, sign * 7.1f, 5.0f }, Vector3{ 1.0f } }));
		}
		EXPECT_TRUE(Intersect(frustum, AABB{ { 0.0f, 0.0f, 0.1f }, Vector3{ 1.0f } }));
		EXPECT_FALSE(Intersect(frustum, AABB{ { 0.0f, 0.0f, -0.1f }, Vector3{ 1.0f } }));
		EXPECT_TRUE(Intersect(frustum, AABB{ { 0.0f, 0.0f, 11.9f }, Vector3{ 1.0f } }));
		EXPECT_FALSE(Intersect(frustum, AABB{ { 0.0f, 0.0f, 12.1f }, Vector3{ 1.0f } }));
	}

	TEST(FrustumTest, SphereUsesItsRealDistance)
	{
		const Frustum frustum = CreatePerspective();
		// The plane is diagonal, so the distance of (x, 0, 5) to it is (x - 5) / sqrt(2)
		EXPECT_TRUE(Intersect(frustum, Sphere{ { 6.4f, 0.0f, 5.0f }, 1.0f }));
		EXPECT_FALSE(Intersect(frustum, Sphere{ { 6.5f, 0.0f, 5.0f }, 1.0f }));
		EXPECT_FALSE(Intersect(frustum, Sphere{ { 0.0f, 0.0f, -5.0f }, 1.0f }));
	}

	TEST(FrustumTest, WorksWithoutPerspective)
	{
		// 4 wide, 2 tall and 10 deep, from the origin
		const Frustum frustum = Frustum::FromViewProjection({
			0.5f, 0.0f, 0.0f, 0.0f,
			0.0f, 1.0f, 0.0f, 0.0f,
			0.0f, 0.0f, 0.1f, 0.0f,
			0.0f, 0.0f, 0.0f, 1.0f });
		EXPECT_TRUE(Intersect(frustum, Sphere{ { 2.9f, 0.0f, 9.0f }, 1.0f }));
		EXPECT_FALSE(Intersect(frustum, Sphere{ { 3.1f, 0.0f, 9.0f }, 1.0f }));
		EXPECT_FALSE(Intersect(frustum, Sphere{ { 0.0f, 0.0f, 11.1f }, 1.0f }));
	}

	TEST(FrustumTest, TransformBoxContainsTheTurnedBox)
	{
		Matrix4 transform = Matrix4::Scaling({ 2.0f, 1.0f, 1.0f });
		transform = transform * Matrix4::RotationZ(Constants::HalfPi);
		transform = transform * Matrix4::Translation({ 10.0f, 0.0f, 0.0f });
		const AABB box = TransformBox({ { 1.0f, 0.0f, 0.0f }, { 1.0f, 2.0f, 3.0f } }, transform);
		EXPECT_NEAR(box.center.x, 10.0f, 0.0001f);
		EXPECT_NEAR(box.center.y, 2.0f, 0.0001f);
		EXPECT_NEAR(box.extend.x, 2.0f, 0.0001f);
		EXPECT_NEAR(box.extend.y, 2.0f, 0.0001f);
		EXPECT_NEAR(box.extend.z, 3.0f, 0.0001f);
	}
}

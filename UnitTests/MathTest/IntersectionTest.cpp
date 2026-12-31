#include "pch.h"
#include <gtest/gtest.h>

#include <algorithm>
#include <random>

using namespace Omega::Math;

namespace MathTest
{
	namespace
	{
		constexpr float kTolerance = 0.0001f;
		constexpr float kNoHit = -1.0f;

		template <class Shape>
		float GetDistance(const Ray& ray, const Shape& shape)
		{
			float distance = kNoHit;
			return Intersect(ray, shape, distance) ? distance : kNoHit;
		}

		// 2 x 2 x 2, turned 45 degrees around Z, so its corners on X are at sqrt(2)
		OBB CreateDiamond(const Vector3& center)
		{
			return { Quaternion::RotationAxis(Vector3::ZAxis, Constants::Pi / 4.0f), center, Vector3{ 1.0f } };
		}
	}

	TEST(IntersectionTest, RayHitsTheNearSideOfABox)
	{
		const AABB box{ { 0.0f, 0.0f, 5.0f }, { 1.0f, 2.0f, 3.0f } };
		EXPECT_NEAR(GetDistance(Ray{}, box), 2.0f, kTolerance);
		EXPECT_NEAR(GetDistance(Ray{ { 0.9f, 1.9f, 20.0f }, { 0.0f, 0.0f, -1.0f } }, box), 12.0f, kTolerance);
		EXPECT_NEAR(GetDistance(Ray{ { -5.0f, 0.0f, 5.0f }, Vector3::XAxis }, box), 4.0f, kTolerance);
		// The distance is in lengths of the direction
		EXPECT_NEAR(GetDistance(Ray{ Vector3::Zero, { 0.0f, 0.0f, 2.0f } }, box), 1.0f, kTolerance);
		// From inside
		EXPECT_EQ(GetDistance(Ray{ { 0.0f, 0.0f, 5.0f }, Vector3::XAxis }, box), 0.0f);
	}

	TEST(IntersectionTest, RayMissesABox)
	{
		const AABB box{ { 0.0f, 0.0f, 5.0f }, { 1.0f, 2.0f, 3.0f } };
		EXPECT_EQ(GetDistance(Ray{ Vector3::Zero, { 0.0f, 0.0f, -1.0f } }, box), kNoHit); // behind
		EXPECT_EQ(GetDistance(Ray{ { 1.1f, 0.0f, 0.0f }, Vector3::ZAxis }, box), kNoHit); // beside
		EXPECT_EQ(GetDistance(Ray{ Vector3::Zero, { 1.0f, 0.0f, 1.0f } }, box), kNoHit); // diagonal
		EXPECT_EQ(GetDistance(Ray{ Vector3::Zero, Vector3::Zero }, box), kNoHit); // without a direction
	}

	TEST(IntersectionTest, RayAgainstATurnedBox)
	{
		const OBB box = CreateDiamond({ 5.0f, 0.0f, 0.0f });
		EXPECT_NEAR(GetDistance(Ray{ Vector3::Zero, Vector3::XAxis }, box), 5.0f - std::sqrt(2.0f), kTolerance);
		EXPECT_NEAR(GetDistance(Ray{ { 0.0f, 1.0f, 0.0f }, Vector3::XAxis }, box), 6.0f - std::sqrt(2.0f), kTolerance);
		EXPECT_EQ(GetDistance(Ray{ { 0.0f, 1.5f, 0.0f }, Vector3::XAxis }, box), kNoHit);
	}

	TEST(IntersectionTest, RayAgainstASphere)
	{
		const Sphere sphere{ { 0.0f, 0.0f, 10.0f }, 2.0f };
		EXPECT_NEAR(GetDistance(Ray{}, sphere), 8.0f, kTolerance);
		EXPECT_NEAR(GetDistance(Ray{ Vector3::Zero, { 0.0f, 0.0f, 4.0f } }, sphere), 2.0f, kTolerance);
		EXPECT_EQ(GetDistance(Ray{ { 0.0f, 0.0f, 11.0f }, Vector3::ZAxis }, sphere), 0.0f); // from inside
		EXPECT_EQ(GetDistance(Ray{ { 2.1f, 0.0f, 0.0f }, Vector3::ZAxis }, sphere), kNoHit); // beside
		EXPECT_EQ(GetDistance(Ray{ { 0.0f, 0.0f, 13.0f }, Vector3::ZAxis }, sphere), kNoHit); // behind
		EXPECT_EQ(GetDistance(Ray{ Vector3::Zero, Vector3::Zero }, sphere), kNoHit); // without a direction
	}

	TEST(IntersectionTest, SphereAgainstSphere)
	{
		const Sphere sphere{ Vector3::Zero, 1.0f };
		EXPECT_TRUE(Intersect(sphere, Sphere{ { 0.0f, 3.0f, 0.0f }, 2.0f })); // they touch
		EXPECT_FALSE(Intersect(sphere, Sphere{ { 0.0f, 3.1f, 0.0f }, 2.0f }));
		EXPECT_TRUE(Intersect(sphere, Sphere{ Vector3::Zero, 0.1f }));
	}

	TEST(IntersectionTest, SphereAgainstBox)
	{
		const AABB box{ { 1.0f, 0.0f, 0.0f }, Vector3{ 1.0f } };
		EXPECT_TRUE(Intersect(Sphere{ { 3.0f, 0.0f, 0.0f }, 1.0f }, box)); // they touch
		EXPECT_FALSE(Intersect(Sphere{ { 3.1f, 0.0f, 0.0f }, 1.0f }, box));
		EXPECT_TRUE(Intersect(Sphere{ box.center, 0.1f }, box));
		// The corner is at (2, 1, 1), and the center is sqrt(3) * 0.6 = 1.04 from it
		EXPECT_FALSE(Intersect(Sphere{ { 2.6f, 1.6f, 1.6f }, 1.0f }, box));
		EXPECT_TRUE(Intersect(Sphere{ { 2.6f, 1.6f, 1.6f }, 1.05f }, box));
	}

	TEST(IntersectionTest, SphereAgainstATurnedBox)
	{
		const OBB box = CreateDiamond(Vector3::Zero);
		EXPECT_TRUE(Intersect(Sphere{ { 2.4f, 0.0f, 0.0f }, 1.0f }, box));
		EXPECT_FALSE(Intersect(Sphere{ { 2.5f, 0.0f, 0.0f }, 1.0f }, box));
	}

	TEST(IntersectionTest, BoxAgainstBoxChecksEveryAxis)
	{
		const AABB box{ { 1.0f, 2.0f, 3.0f }, { 1.0f, 2.0f, 3.0f } };
		EXPECT_TRUE(Intersect(box, box));
		EXPECT_TRUE(Intersect(box, AABB{ { 3.0f, 2.0f, 3.0f }, Vector3{ 1.0f } })); // they touch
		EXPECT_FALSE(Intersect(box, AABB{ { 3.1f, 2.0f, 3.0f }, Vector3{ 1.0f } }));
		EXPECT_FALSE(Intersect(box, AABB{ { 1.0f, -1.1f, 3.0f }, Vector3{ 1.0f } }));
		EXPECT_FALSE(Intersect(box, AABB{ { 1.0f, 2.0f, 7.1f }, Vector3{ 1.0f } }));
	}

	TEST(IntersectionTest, BoxAgainstATurnedBox)
	{
		const AABB box{ Vector3::Zero, Vector3{ 1.0f } };
		// The corner of the diamond is sqrt(2) = 1.414 from its center
		EXPECT_TRUE(Intersect(box, CreateDiamond({ 2.4f, 0.0f, 0.0f })));
		EXPECT_FALSE(Intersect(box, CreateDiamond({ 2.5f, 0.0f, 0.0f })));
		// Here the boxes around them overlap, and only a side of the diamond shows the gap
		EXPECT_FALSE(Intersect(box, CreateDiamond({ 1.8f, 1.8f, 0.0f })));
		EXPECT_TRUE(Intersect(box, CreateDiamond({ 1.6f, 1.6f, 0.0f })));
	}

	TEST(IntersectionTest, TurnedBoxesWithCrossedEdges)
	{
		// Two long bars, each standing on an edge, one along X and the other along Y. Their edges face each other on Z,
		// and only the direction between the edges shows the gap.
		const OBB alongX{ Quaternion::RotationAxis(Vector3::XAxis, Constants::Pi / 4.0f), Vector3::Zero, { 10.0f, 1.0f, 1.0f } };
		OBB alongY{ Quaternion::RotationAxis(Vector3::YAxis, Constants::Pi / 4.0f), { 0.0f, 0.0f, 2.8f }, { 1.0f, 10.0f, 1.0f } };
		EXPECT_TRUE(Intersect(alongX, alongY));
		alongY.center.z = 2.9f;
		EXPECT_FALSE(Intersect(alongX, alongY));
	}

	// Any point that is in both boxes proves that they touch, and the order of the boxes does not matter
	TEST(IntersectionTest, TurnedBoxesAgreeWithTheirPoints)
	{
		std::mt19937 generator(7);
		std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
		const auto createBox = [&]
		{
			const Vector3 axis = Normalize(Vector3{ unit(generator), unit(generator), unit(generator) + 2.0f });
			return OBB{ Quaternion::RotationAxis(axis, unit(generator) * Constants::Pi),
				{ unit(generator) * 2.0f, unit(generator) * 2.0f, unit(generator) * 2.0f },
				{ 1.1f + unit(generator), 1.1f + unit(generator), 1.1f + unit(generator) } };
		};

		int hits = 0;
		int misses = 0;
		for (int i = 0; i < 300; ++i)
		{
			const OBB a = createBox();
			const OBB b = createBox();
			const bool intersects = Intersect(a, b);
			EXPECT_EQ(intersects, Intersect(b, a));
			(intersects ? hits : misses) += 1;

			const Matrix4 rotation = Matrix4::RotationQuaternion(a.rot);
			bool hasCommonPoint = false;
			constexpr int steps = 12;
			for (int p = 0; p < steps * steps * steps && !hasCommonPoint; ++p)
			{
				const auto getOffset = [](int step) { return static_cast<float>(step) / (steps - 1) * 1.98f - 0.99f; };
				const Vector3 local{ getOffset(p % steps) * a.extend.x, getOffset(p / steps % steps) * a.extend.y,
					getOffset(p / steps / steps) * a.extend.z };
				hasCommonPoint = IsContained(TransformNormal(local, rotation) + a.center, b);
			}
			if (hasCommonPoint)
			{
				EXPECT_TRUE(intersects) << "pair " << i;
			}
		}
		EXPECT_GT(hits, 50);
		EXPECT_GT(misses, 50);
	}
}

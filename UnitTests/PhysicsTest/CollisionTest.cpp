#include <Physics/Inc/Physics.h>
#include <Physics/Inc/Particle.h>
#include <gtest/gtest.h>

using namespace Omega::Math;
using namespace Omega::Physics;

namespace PhysicsTest
{
	constexpr float kTolerance = 0.0001f;

	void ExpectNear(const Vector3& actual, const Vector3& expected)
	{
		EXPECT_NEAR(actual.x, expected.x, kTolerance);
		EXPECT_NEAR(actual.y, expected.y, kTolerance);
		EXPECT_NEAR(actual.z, expected.z, kTolerance);
	}

	TEST(CollisionTest, TwoSpheres)
	{
		const Sphere sphere{ { 1.0f, 0.0f, 0.0f }, 1.0f };
		EXPECT_FALSE(Collide(sphere, Sphere{ { 4.0f, 0.0f, 0.0f }, 2.0f })); // only touches

		const auto contact = Collide(sphere, Sphere{ { 3.5f, 0.0f, 0.0f }, 2.0f });
		ASSERT_TRUE(contact);
		ExpectNear(contact->normal, -Vector3::XAxis); // points to the first sphere
		EXPECT_NEAR(contact->depth, 0.5f, kTolerance);

		const auto samePoint = Collide(sphere, sphere);
		ASSERT_TRUE(samePoint);
		EXPECT_NEAR(Magnitude(samePoint->normal), 1.0f, kTolerance);
		EXPECT_NEAR(samePoint->depth, 2.0f, kTolerance);
	}

	TEST(CollisionTest, SphereAndPlane)
	{
		const Plane plane{ Vector3::YAxis, 2.0f };
		EXPECT_FALSE(Collide(Sphere{ { 0.0f, 3.0f, 0.0f }, 1.0f }, plane)); // only touches

		const auto contact = Collide(Sphere{ { 5.0f, 2.75f, 0.0f }, 1.0f }, plane);
		ASSERT_TRUE(contact);
		ExpectNear(contact->normal, Vector3::YAxis);
		EXPECT_NEAR(contact->depth, 0.25f, kTolerance);

		const auto behind = Collide(Sphere{ { 0.0f, -8.0f, 0.0f }, 1.0f }, plane);
		ASSERT_TRUE(behind);
		EXPECT_NEAR(behind->depth, 11.0f, kTolerance);
	}

	TEST(CollisionTest, SphereAndBoxFaceEdgeAndCorner)
	{
		const OBB box{ Quaternion::Identity, Vector3::Zero, { 1.0f, 2.0f, 3.0f } };
		const auto collide = [&box](const Vector3& center)
		{
			return Collide(Sphere{ center, 1.0f }, center, box);
		};

		const auto face = collide({ 0.5f, 2.75f, 0.0f });
		ASSERT_TRUE(face);
		ExpectNear(face->normal, Vector3::YAxis);
		EXPECT_NEAR(face->depth, 0.25f, kTolerance);

		// 0.3 and 0.4 away from the edge, so the distance is 0.5
		const auto edge = collide({ 1.3f, 2.4f, 0.0f });
		ASSERT_TRUE(edge);
		ExpectNear(edge->normal, { 0.6f, 0.8f, 0.0f });
		EXPECT_NEAR(edge->depth, 0.5f, kTolerance);

		// Inside the box made larger by the radius, but too far from the corner
		EXPECT_FALSE(collide({ 1.9f, 2.9f, 3.9f }));
		EXPECT_FALSE(collide({ 0.0f, 3.0f, 0.0f })); // only touches
	}

	TEST(CollisionTest, SphereAndRotatedBox)
	{
		const Quaternion rotation = Quaternion::RotationAxis(Vector3::ZAxis, Constants::Pi * 0.5f);
		const OBB box{ rotation, { 10.0f, 0.0f, 0.0f }, { 1.0f, 4.0f, 1.0f } }; // the long side is now along X

		const Vector3 center{ 14.5f, 0.0f, 0.0f };
		const auto contact = Collide(Sphere{ center, 1.0f }, center, box);
		ASSERT_TRUE(contact);
		ExpectNear(contact->normal, Vector3::XAxis);
		EXPECT_NEAR(contact->depth, 0.5f, kTolerance);

		const Vector3 above{ 10.0f, 2.5f, 0.0f };
		EXPECT_FALSE(Collide(Sphere{ above, 1.0f }, above, box));
	}

	TEST(CollisionTest, SphereLeavesTheBoxByTheFaceItEntered)
	{
		const OBB box{ Quaternion::Identity, Vector3::Zero, { 5.0f, 0.5f, 5.0f } };

		// Closer to the bottom, but it came from the top
		const auto inside = Collide(Sphere{ { 0.0f, -0.25f, 0.0f }, 1.0f }, { 0.0f, 2.0f, 0.0f }, box);
		ASSERT_TRUE(inside);
		ExpectNear(inside->normal, Vector3::YAxis);
		EXPECT_NEAR(inside->depth, 1.75f, kTolerance);

		const auto through = Collide(Sphere{ { 0.0f, -4.0f, 0.0f }, 1.0f }, { 0.0f, 2.0f, 0.0f }, box);
		ASSERT_TRUE(through);
		ExpectNear(through->normal, Vector3::YAxis);
		EXPECT_NEAR(through->depth, 5.5f, kTolerance);

		// It has always been inside, so it leaves by the nearest face
		const auto always = Collide(Sphere{ { 0.0f, -0.25f, 0.0f }, 1.0f }, Vector3::Zero, box);
		ASSERT_TRUE(always);
		ExpectNear(always->normal, -Vector3::YAxis);
		EXPECT_NEAR(always->depth, 1.25f, kTolerance);

		EXPECT_FALSE(Collide(Sphere{ { 9.0f, -4.0f, 0.0f }, 1.0f }, { 9.0f, 4.0f, 0.0f }, box)); // passes beside it
	}
}

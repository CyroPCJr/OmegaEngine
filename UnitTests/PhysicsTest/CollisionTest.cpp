#include <Physics/Inc/Physics.h>
#include <Physics/Inc/Particle.h>
#include <gtest/gtest.h>

#include <random>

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

	TEST(CollisionTest, BoxOnBoxTouchesWithTheWholeCommonArea)
	{
		const OBB floor{ Quaternion::Identity, Vector3::Zero, { 5.0f, 1.0f, 5.0f } };
		const OBB box{ Quaternion::Identity, { 4.5f, 1.9f, 0.0f }, Vector3::One }; // half of a unit is beyond the edge

		for (const bool boxIsFirst : { true, false })
		{
			const BoxContact contact = boxIsFirst ? Collide(box, floor) : Collide(floor, box);
			ExpectNear(contact.normal, boxIsFirst ? Vector3::YAxis : -Vector3::YAxis);
			ASSERT_EQ(contact.count, 4u);
			for (size_t i = 0; i < contact.count; ++i)
			{
				EXPECT_NEAR(contact.points[i].depth, 0.1f, kTolerance);
				EXPECT_GE(contact.points[i].position.x, 3.5f - kTolerance);
				EXPECT_LE(contact.points[i].position.x, 5.0f + kTolerance);
				EXPECT_NEAR(Abs(contact.points[i].position.z), 1.0f, kTolerance);
			}
		}
	}

	TEST(CollisionTest, TurnedBoxOnBoxHasEightPoints)
	{
		const OBB box{ Quaternion::Identity, Vector3::Zero, Vector3::One };
		const OBB turned{ Quaternion::RotationAxis(Vector3::YAxis, Constants::Pi * 0.25f), { 0.0f, 1.9f, 0.0f }, Vector3::One };
		const BoxContact contact = Collide(turned, box);
		ExpectNear(contact.normal, Vector3::YAxis);
		EXPECT_EQ(contact.count, 8u);
	}

	TEST(CollisionTest, CrossedEdgesTouchInOnePoint)
	{
		// Two boxes with an edge up and an edge down, one along Z and the other along X
		const OBB below{ Quaternion::RotationAxis(Vector3::ZAxis, Constants::Pi * 0.25f), Vector3::Zero, Vector3::One };
		const OBB above{ Quaternion::RotationAxis(Vector3::XAxis, Constants::Pi * 0.25f), { 0.2f, (2.0f * std::sqrt(2.0f)) - 0.1f, 0.3f }, Vector3::One };
		const BoxContact contact = Collide(above, below);
		ASSERT_EQ(contact.count, 1u);
		ExpectNear(contact.normal, Vector3::YAxis);
		EXPECT_NEAR(contact.points[0].depth, 0.1f, kTolerance);
		ExpectNear(contact.points[0].position, { 0.0f, std::sqrt(2.0f) - 0.05f, 0.3f });
	}

	TEST(CollisionTest, BoxesApartDoNotTouch)
	{
		const OBB box{ Quaternion::Identity, Vector3::Zero, Vector3::One };
		EXPECT_EQ(Collide(box, OBB{ Quaternion::Identity, { 0.0f, 2.01f, 0.0f }, Vector3::One }).count, 0u);

		// The boxes around them overlap, but the corner of the turned one does not reach the other
		const OBB turned{ Quaternion::RotationAxis(Vector3::ZAxis, Constants::Pi * 0.25f), { 2.0f, 2.0f, 0.0f }, Vector3::One };
		EXPECT_EQ(Collide(box, turned).count, 0u);
	}

	TEST(CollisionTest, BoxAndPlane)
	{
		const Plane plane{ Vector3::YAxis, 1.0f };
		const OBB box{ Quaternion::Identity, { 0.0f, 1.9f, 0.0f }, Vector3::One };
		const BoxContact contact = Collide(box, plane);
		ASSERT_EQ(contact.count, 4u);
		EXPECT_NEAR(contact.points[0].depth, 0.1f, kTolerance);
		EXPECT_EQ(Collide(OBB{ Quaternion::Identity, { 0.0f, 2.1f, 0.0f }, Vector3::One }, plane).count, 0u);
	}

	TEST(CollisionTest, StaticBoxOnlySkipsSpheresWithoutContact)
	{
		std::mt19937 generator(7);
		std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
		const auto randomVector = [&](float size) { return Vector3(unit(generator), unit(generator), unit(generator)) * size; };

		int contacts = 0;
		int skipped = 0;
		for (int i = 0; i < 20000; ++i)
		{
			const Vector3 center = randomVector(i % 2 == 0 ? 10.0f : 1000.0f);
			const Vector3 axis = randomVector(1.0f) + Vector3(0.0f, 2.0f, 0.0f);
			const Vector3 extend = Vector3(1.1f) + randomVector(1.0f);
			const StaticBox box(OBB{ Quaternion::RotationAxis(axis, unit(generator) * Constants::Pi), center, extend });
			const Sphere sphere{ center + randomVector(4.0f), 0.6f + (0.5f * unit(generator)) };
			const Vector3 previousCenter = sphere.center + randomVector(4.0f);

			const bool mayTouch = box.MayTouch(sphere, previousCenter);
			const bool hasContact = Collide(sphere, previousCenter, box.obb).has_value();
			ASSERT_TRUE(mayTouch || !hasContact) << "case " << i;
			contacts += hasContact ? 1 : 0;
			skipped += mayTouch ? 0 : 1;
		}
		// The cases have to cover both sides
		EXPECT_GT(contacts, 1000);
		EXPECT_GT(skipped, 1000);
	}

	TEST(CollisionTest, StaticBoxDoesNotSkipASphereThatCrossedIt)
	{
		const StaticBox box(OBB{ Quaternion::Identity, Vector3::Zero, { 5.0f, 0.1f, 5.0f } });
		EXPECT_TRUE(box.MayTouch({ { 0.0f, -3.0f, 0.0f }, 0.1f }, { 0.0f, 3.0f, 0.0f }));
		EXPECT_FALSE(box.MayTouch({ { 0.0f, 3.0f, 0.0f }, 0.1f }, { 0.0f, 4.0f, 0.0f }));
	}
}

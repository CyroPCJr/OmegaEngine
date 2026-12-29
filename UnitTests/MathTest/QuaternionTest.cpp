#include "pch.h"
#include <gtest/gtest.h>

using namespace Omega::Math;

namespace MathTest
{

	const float tolerance = 0.000001f;

	TEST(QuaterionTest, TestConstructor)
	{
		const Quaternion q0;
		ASSERT_EQ(q0.x, 0.0f);
		ASSERT_EQ(q0.y, 0.0f);
		ASSERT_EQ(q0.z, 0.0f);
		ASSERT_EQ(q0.w, 1.0f);

		const Quaternion q1(1.0f, 2.0f, 3.0f, 4.0f);
		ASSERT_EQ(q1.x, 1.0f);
		ASSERT_EQ(q1.y, 2.0f);
		ASSERT_EQ(q1.z, 3.0f);
		ASSERT_EQ(q1.w, 4.0f);
	}

	TEST(QuaterionTest, TestStatics)
	{
		const Quaternion zero = Quaternion::Zero;
		ASSERT_EQ(zero.x, 0.0f);
		ASSERT_EQ(zero.y, 0.0f);
		ASSERT_EQ(zero.z, 0.0f);
		ASSERT_EQ(zero.w, 0.0f);

		const Quaternion identity = Quaternion::Identity;
		ASSERT_EQ(identity.x, 0.0f);
		ASSERT_EQ(identity.y, 0.0f);
		ASSERT_EQ(identity.z, 0.0f);
		ASSERT_EQ(identity.w, 1.0f);
	}

	TEST(QuaterionTest, TestNegation)
	{
		const Quaternion q0(1.0f, 2.0f, 3.0f, 4.0f);
		const Quaternion q1 = -q0;

		ASSERT_EQ(q1.x, -1.0f);
		ASSERT_EQ(q1.y, -2.0f);
		ASSERT_EQ(q1.z, -3.0f);
		ASSERT_EQ(q1.w, -4.0f);
	}

	TEST(QuaterionTest, TestAddition)
	{
		const Quaternion q0(1.0f, 1.0f, 1.0f, 1.5f);
		const Quaternion q1(1.0f, -1.0f, 0.0f, -0.5f);
		const Quaternion q2 = q0 + q1;

		ASSERT_EQ(q2.x, 2.0f);
		ASSERT_EQ(q2.y, 0.0f);
		ASSERT_EQ(q2.z, 1.0f);
		ASSERT_EQ(q2.w, 1.0f);
	}

	TEST(QuaterionTest, TestSubtraction)
	{
		const Quaternion q0(1.0f, 1.0f, 1.0f, 1.5f);
		const Quaternion q1(1.0f, -1.0f, 0.0f, -0.5f);
		const Quaternion q2 = q0 - q1;

		ASSERT_EQ(q2.x, 0.0f);
		ASSERT_EQ(q2.y, 2.0f);
		ASSERT_EQ(q2.z, 1.0f);
		ASSERT_EQ(q2.w, 2.0f);
	}

	TEST(QuaterionTest, TestScalarMultiply)
	{
		const Quaternion q0(1.0f, 2.0f, 3.0f, 4.0f);
		const Quaternion q1 = q0 * 0.5f;

		ASSERT_EQ(q1.x, 0.5f);
		ASSERT_EQ(q1.y, 1.0f);
		ASSERT_EQ(q1.z, 1.5f);
		ASSERT_EQ(q1.w, 2.0f);
	}

	TEST(QuaterionTest, TestMultiply)
	{
		const Quaternion q0(1.0f, 1.0f, 1.0f, 1.5f);
		const Quaternion q1(1.0f, -1.0f, 0.0f, -0.5f);
		const Quaternion q2 = q0 * q1;

		ASSERT_EQ(q2.x, 2.0f);
		ASSERT_EQ(q2.y, -1.0f);
		ASSERT_EQ(q2.z, -2.5f);
		ASSERT_EQ(q2.w, -0.75f);
	}

	TEST(QuaterionTest, TestConjugate)
	{
		Quaternion q(1.0f, 1.0f, 1.0f, 1.5f);
		const Quaternion result = q.Conjugate();

		ASSERT_EQ(result.x, -1.0f);
		ASSERT_EQ(result.y, -1.0f);
		ASSERT_EQ(result.z, -1.0f);
		ASSERT_EQ(result.w, 1.5f);
	}

	TEST(QuaterionTest, TestFromAxisAngle)
	{
		const Quaternion q0 = Quaternion::RotationAxis({ 1.0f, -1.0f, 2.0f }, 1.5f);

		ASSERT_NEAR(q0.x, 0.2782779f, tolerance);
		ASSERT_NEAR(q0.y, -0.2782779f, tolerance);
		ASSERT_NEAR(q0.z, 0.5565557f, tolerance);
		ASSERT_NEAR(q0.w, 0.7316889f, tolerance);
	}

	TEST(QuaterionTest, TestFromMatrix)
	{
		const Quaternion qx = Quaternion::RotationMatrix(Matrix4::RotationX(0.72f));
		const Quaternion qy = Quaternion::RotationMatrix(Matrix4::RotationY(0.84f));
		const Quaternion qz = Quaternion::RotationMatrix(Matrix4::RotationZ(0.96f));
		const Quaternion qa = Quaternion::RotationMatrix(Matrix4::RotationAxis({ 3.0f, -2.0f, 1.0f }, 0.44f));

		ASSERT_NEAR(qx.x, 0.3522742f, tolerance);
		ASSERT_NEAR(qx.y, 0.0f, tolerance);
		ASSERT_NEAR(qx.z, 0.0f, tolerance);
		ASSERT_NEAR(qx.w, 0.9358968f, tolerance);

		ASSERT_NEAR(qy.x, 0.0f, tolerance);
		ASSERT_NEAR(qy.y, 0.4077605f, tolerance);
		ASSERT_NEAR(qy.z, 0.0f, tolerance);
		ASSERT_NEAR(qy.w, 0.9130889f, tolerance);

		ASSERT_NEAR(qz.x, 0.0f, tolerance);
		ASSERT_NEAR(qz.y, 0.0f, tolerance);
		ASSERT_NEAR(qz.z, 0.4617792f, tolerance);
		ASSERT_NEAR(qz.w, 0.8869949f, tolerance);

		ASSERT_NEAR(qa.x, 0.174973f, tolerance);
		ASSERT_NEAR(qa.y, -0.1166486f, tolerance);
		ASSERT_NEAR(qa.z, 0.0583243f, tolerance);
		ASSERT_NEAR(qa.w, 0.9758974f, tolerance);
	}

	TEST(QuaterionTest, TestFromLook)
	{
		const Quaternion q0 = Quaternion::RotationLook({ 1.0f, 1.0f, 1.0f });

		ASSERT_NEAR(q0.x, -0.279848129f, 0.000001f);
		ASSERT_NEAR(q0.y, 0.364705175f, 0.000001f);
		ASSERT_NEAR(q0.z, 0.115916900f, 0.000001f);
		ASSERT_NEAR(q0.w, 0.880476236f, 0.000001f);
	}

	TEST(QuaterionTest, TestFromFromTo)
	{
		const Quaternion q0 = Quaternion::RotationFromTo({ 0.0f, 0.0f, 1.0f }, { 1.0f, 1.0f, 1.0f });

		ASSERT_NEAR(q0.x, -0.325057596f, tolerance);
		ASSERT_NEAR(q0.y, 0.325057596f, tolerance);
		ASSERT_NEAR(q0.z, 0.000000000f, tolerance);
		ASSERT_NEAR(q0.w, 0.888073862f, tolerance);
	}

	TEST(QuaterionTest, TestToMatrix)
	{
		const Vector3 axis{ -1.0f, 1.0f, 1.0f };
		constexpr float angle = 0.45f;
		Matrix4 m0 = Matrix4::RotationQuaternion(Quaternion::RotationAxis(axis, angle));
		Matrix4 m1 = Matrix4::RotationAxis(axis, angle);

		ASSERT_NEAR(m0._11, m1._11, tolerance);
		ASSERT_NEAR(m0._12, m1._12, tolerance);
		ASSERT_NEAR(m0._13, m1._13, tolerance);
		ASSERT_NEAR(m0._14, m1._14, tolerance);

		ASSERT_NEAR(m0._21, m1._21, tolerance);
		ASSERT_NEAR(m0._22, m1._22, tolerance);
		ASSERT_NEAR(m0._23, m1._23, tolerance);
		ASSERT_NEAR(m0._24, m1._24, tolerance);

		ASSERT_NEAR(m0._31, m1._31, tolerance);
		ASSERT_NEAR(m0._32, m1._32, tolerance);
		ASSERT_NEAR(m0._33, m1._33, tolerance);
		ASSERT_NEAR(m0._34, m1._34, tolerance);

		ASSERT_NEAR(m0._41, m1._41, tolerance);
		ASSERT_NEAR(m0._42, m1._42, tolerance);
		ASSERT_NEAR(m0._43, m1._43, tolerance);
		ASSERT_NEAR(m0._44, m1._44, tolerance);

		constexpr size_t size = m0.v.size();
		for (size_t i = 0 ; i < size; ++i)
		{
			ASSERT_NEAR(m0.v.at(i), m1.v.at(i), tolerance);
		}
	}

	TEST(QuaterionTest, TestMagitude)
	{
		constexpr Quaternion q0(1.0f, 2.0f, 3.0f, 4.0f);
		const float magnitude = Magnitude(q0);

		ASSERT_NEAR(magnitude, 5.47722578f, tolerance);
	}

	TEST(QuaterionTest, TestNormalize)
	{
		// Case 1
		Quaternion q0(1.0f, 2.0f, 3.0f, 4.0f);
		Quaternion q1 = Normalize(q0);

		ASSERT_NEAR(q1.x, 0.1825742f, tolerance);
		ASSERT_NEAR(q1.y, 0.3651484f, tolerance);
		ASSERT_NEAR(q1.z, 0.5477226f, tolerance);
		ASSERT_NEAR(q1.w, 0.7302967f, tolerance);

		// Case 2
		q0 = Quaternion(0.4f, 0.2f, -1.3f, -0.5f);
		q1 = Normalize(q0);
		ASSERT_NEAR(q1.x, 0.2734343708f, tolerance);
		ASSERT_NEAR(q1.y, 0.1367171854f, tolerance);
		ASSERT_NEAR(q1.z, -0.888661705f, tolerance);
		ASSERT_NEAR(q1.w, -0.3417929635f, tolerance);

		// Case 3
		q0 = Quaternion(0.f, 0.f, 0.f, 0.2f);
		q1 = Normalize(q0);
		ASSERT_NEAR(q1.x, 0.f, tolerance);
		ASSERT_NEAR(q1.y, 0.f, tolerance);
		ASSERT_NEAR(q1.z, 0.f, tolerance);
		ASSERT_NEAR(q1.w, 1.f, tolerance);

		// Case 4
		q0 = Quaternion(0.5f, 0.5f, -0.5f, 0.5f);
		q1 = Normalize(q0);
		ASSERT_NEAR(q1.x, 0.5f, tolerance);
		ASSERT_NEAR(q1.y, 0.5f, tolerance);
		ASSERT_NEAR(q1.z, -0.5f, tolerance);
		ASSERT_NEAR(q1.w, 0.5f, tolerance);
	}

	TEST(QuaterionTest, TestLerp)
	{
		// Case 1
		Quaternion q1(-27.0f, 83.0f, 32.0f, -153.0f);
		Quaternion q2(36.0f, -64.0f, 12.0f, 24.0f);
		Quaternion q = Lerp(q1, q2, 0.25f);

		ASSERT_NEAR(q.x, -0.1972026f, tolerance);
		ASSERT_NEAR(q.y, 0.5275592f, tolerance);
		ASSERT_NEAR(q.z, 0.1415814f, tolerance);
		ASSERT_NEAR(q.w, -0.8140929f, tolerance);

		// Case 2
		q1 = Quaternion(0.3535534f, -0.1464466f, 0.3535534f, 0.8535535f);
		q2 = Quaternion(0.3919183f, 0.3196269f, -0.8430416f, -0.1830837f);
		q = Lerp(q1, q2, 1.38f);
		ASSERT_NEAR(q.x, 0.3919183f, tolerance);
		ASSERT_NEAR(q.y, 0.3196269f, tolerance);
		ASSERT_NEAR(q.z, -0.8430416f, tolerance);
		ASSERT_NEAR(q.w, -0.1830837f, tolerance);

		// Case 3
		q1 = Quaternion(0.3535534f, -0.1464466f, 0.3535534f, 0.8535535f);
		q2 = Quaternion(0.3919183f, 0.3196269f, -0.8430416f, -0.1830837f);
		q = Lerp(q1, q2, 0.f);
		ASSERT_NEAR(q.x, 0.3535534f, tolerance);
		ASSERT_NEAR(q.y, -0.1464466f, tolerance);
		ASSERT_NEAR(q.z, 0.3535534f, tolerance);
		ASSERT_NEAR(q.w, 0.8535534f, tolerance);

		// Case 4
		q1 = Quaternion(0.f, 0.7071068f, 0.f, 0.7071068f);
		q2 = Quaternion(0.f, 0.7071068f, 0.f, 0.7071068f);
		q = Lerp(q1, q2, -0.32f);
		ASSERT_NEAR(q.x, 0.f, tolerance);
		ASSERT_NEAR(q.y, 0.7071068f, tolerance);
		ASSERT_NEAR(q.z, 0.f, tolerance);
		ASSERT_NEAR(q.w, 0.7071068f, tolerance);
	}

	TEST(QuaterionTest, TestLerpUnclamped)
	{
		// Case 1
		Quaternion q1 = Quaternion(-27.f, 83.f, 32.f, -153.f);
		Quaternion q2 = Quaternion(36.f, -64.f, 12.f, 24.f);
		Quaternion q = LerpUnclamped(q1, q2, 0.25f);

		ASSERT_NEAR(q.x, -0.1972026f, tolerance);
		ASSERT_NEAR(q.y, 0.5275592f, tolerance);
		ASSERT_NEAR(q.z, 0.1415814f, tolerance);
		ASSERT_NEAR(q.w, -0.8140929f, tolerance);

		// Case 2
		q1 = Quaternion(0.3535534f, -0.1464466f, 0.3535534f, 0.8535535f);
		q2 = Quaternion(0.3919183f, 0.3196269f, -0.8430416f, -0.1830837f);
		q = LerpUnclamped(q1, q2, 1.38f);
		ASSERT_NEAR(q.x, -0.5227136f, tolerance);
		ASSERT_NEAR(q.y, -0.2983902f, tolerance);
		ASSERT_NEAR(q.z, 0.7966512f, tolerance);
		ASSERT_NEAR(q.w, -0.05550352f, tolerance);

		// Case 3
		q1 = Quaternion(0.3535534f, -0.1464466f, 0.3535534f, 0.8535535f);
		q2 = Quaternion(0.3919183f, 0.3196269f, -0.8430416f, -0.1830837f);
		q = LerpUnclamped(q1, q2, 0.f);
		ASSERT_NEAR(q.x, 0.3535534f, tolerance);
		ASSERT_NEAR(q.y, -0.1464466f, tolerance);
		ASSERT_NEAR(q.z, 0.3535534f, tolerance);
		ASSERT_NEAR(q.w, 0.8535534f, tolerance);

		// Case 4
		q1 = Quaternion(0.f, 0.7071068f, 0.f, 0.7071068f);
		q2 = Quaternion(0.f, 0.7071068f, 0.f, 0.7071068f);
		q = LerpUnclamped(q1, q2, -0.32f);
		ASSERT_NEAR(q.x, 0.f, tolerance);
		ASSERT_NEAR(q.y, 0.7071068f, tolerance);
		ASSERT_NEAR(q.z, 0.f, tolerance);
		ASSERT_NEAR(q.w, 0.7071068f, tolerance);

		// Case 5
		q1 = Quaternion(0.f, 0.7071068f, 0.f, 0.7071068f);
		q2 = Quaternion(0.3919183f, 0.3196269f, -0.8430416f, -0.1830837f);
		q = LerpUnclamped(q1, q2, -1.73f);
		ASSERT_NEAR(q.x, -0.219588f, tolerance);
		ASSERT_NEAR(q.y, 0.4461099f, tolerance);
		ASSERT_NEAR(q.z, 0.4723479f, tolerance);
		ASSERT_NEAR(q.w, 0.7277737f, tolerance);
	}

	TEST(QuaterionTest, TestSlerp)
	{
		// Case 1
		Quaternion q1 = Quaternion::RotationAxis({ 1.0f, 2.0f, 3.0f }, 4.0f);
		Quaternion q2 = Quaternion::RotationAxis({ 1.0f, -1.0f, 2.0f }, -2.0f);
		Quaternion q = Slerp(q1, q2, 0.47f);

		ASSERT_NEAR(q.x, 0.320419908f, tolerance);
		ASSERT_NEAR(q.y, 0.104300126f, tolerance);
		ASSERT_NEAR(q.z, 0.782413125f, tolerance);
		ASSERT_NEAR(q.w, -0.523719609f, tolerance);

		// Case 2
		q1 = Quaternion(-27.0f, 83.0f, 32.0f, -153.0f);
		q2 = Quaternion(36.0f, -64.0f, 12.0f, 24.0f);
		q = Slerp(q1, q2, 0.25f);

		ASSERT_NEAR(q.x, -0.1972026f, tolerance);
		ASSERT_NEAR(q.y, 0.5275592f, tolerance);
		ASSERT_NEAR(q.z, 0.1415814f, tolerance);
		ASSERT_NEAR(q.w, -0.8140929f, tolerance);

		// Case 3
		q1 = Quaternion(0.3535534f, -0.1464466f, 0.3535534f, 0.8535535f);
		q2 = Quaternion(0.3919183f, 0.3196269f, -0.8430416f, -0.1830837f);
		q = Slerp(q1, q2, 1.38f);

		ASSERT_NEAR(q.x, 0.3919183f, tolerance);
		ASSERT_NEAR(q.y, 0.3196269f, tolerance);
		ASSERT_NEAR(q.z, -0.8430416f, tolerance);
		ASSERT_NEAR(q.w, -0.1830837f, tolerance);

		// Case 4
		q1 = Quaternion(0.3535534f, -0.1464466f, 0.3535534f, 0.8535535f);
		q2 = Quaternion(0.3919183f, 0.3196269f, -0.8430416f, -0.1830837f);
		q = Slerp(q1, q2, 0.f);

		ASSERT_NEAR(q.x, 0.3535534f, tolerance);
		ASSERT_NEAR(q.y, -0.1464466f, tolerance);
		ASSERT_NEAR(q.z, 0.3535534f, tolerance);
		ASSERT_NEAR(q.w, 0.8535534f, tolerance);

		// Case 5
		q1 = Quaternion(0.f, 0.7071068f, 0.f, 0.7071068f);
		q2 = Quaternion(0.f, 0.7071068f, 0.f, 0.7071068f);
		q = Slerp(q1, q2, -0.32f);

		ASSERT_NEAR(q.x, 0.f, tolerance);
		ASSERT_NEAR(q.y, 0.7071068f, tolerance);
		ASSERT_NEAR(q.z, 0.f, tolerance);
		ASSERT_NEAR(q.w, 0.7071068f, tolerance);

	}

	TEST(QuaterionTest, RotationFromToOppositeDirections)
	{
		constexpr float rotationTolerance = 0.00001f;
		// Z is parallel to the first axis that the function tries, so it covers the fallback.
		for (const Vector3& from : { Vector3::XAxis, Vector3::YAxis, Vector3::ZAxis })
		{
			const Quaternion q = Quaternion::RotationFromTo(from, -from);
			const Vector3 rotated = TransformNormal(from, Matrix4::RotationQuaternion(q));
			ASSERT_NEAR(rotated.x, -from.x, rotationTolerance);
			ASSERT_NEAR(rotated.y, -from.y, rotationTolerance);
			ASSERT_NEAR(rotated.z, -from.z, rotationTolerance);
		}
	}
}

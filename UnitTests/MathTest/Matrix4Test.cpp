#include "pch.h"
#include <gtest/gtest.h>

using namespace Omega::Math;

namespace MathTest
{

	TEST(Matrix4Test, IdentityMatrixTest)
	{
		Matrix4 ide = Matrix4::Identity;
		ASSERT_EQ(ide._11, 1.f);
		ASSERT_EQ(ide._12, 0.f);
		ASSERT_EQ(ide._13, 0.f);
		ASSERT_EQ(ide._14, 0.f);
		ASSERT_EQ(ide._21, 0.f);
		ASSERT_EQ(ide._22, 1.f);
		ASSERT_EQ(ide._23, 0.f);
		ASSERT_EQ(ide._24, 0.f);
		ASSERT_EQ(ide._31, 0.f);
		ASSERT_EQ(ide._32, 0.f);
		ASSERT_EQ(ide._33, 1.f);
		ASSERT_EQ(ide._34, 0.f);
		ASSERT_EQ(ide._41, 0.f);
		ASSERT_EQ(ide._42, 0.f);
		ASSERT_EQ(ide._43, 0.f);
		ASSERT_EQ(ide._44, 1.f);
	}

	TEST(Matrix4Test, MultiplicationTest)
	{
		Matrix4 A{ 9.f, 2.f, 1.f, 9.f,
				5.f, 5.f, 7.f, 8.f,
				9.f, 7.f, 5.f, 10.f,
				1.f, 1.f, 2.f, 7.f };
		Matrix4 B{ 2.f, 3.f, 1.f, 9.f,
				1.f, 4.f, 9.f, 6.f,
				5.f, 9.f, 10.f, 7.f,
				7.f, 10.f, 6.f, 5.f };
		// operator *
		Matrix4 C =A* B;
		ASSERT_EQ(C._11, 88.f);
		ASSERT_EQ(C._12, 134.f);
		ASSERT_EQ(C._13, 91.f);
		ASSERT_EQ(C._14, 145.f);
						 
		ASSERT_EQ(C._21, 106.f);
		ASSERT_EQ(C._22, 178.f);
		ASSERT_EQ(C._23, 168.f);
		ASSERT_EQ(C._24, 164.f);

		ASSERT_EQ(C._31, 120.f);
		ASSERT_EQ(C._32, 200.f);
		ASSERT_EQ(C._33, 182.f);
		ASSERT_EQ(C._34, 208.f);

		ASSERT_EQ(C._41, 62.f);
		ASSERT_EQ(C._42, 95.f);
		ASSERT_EQ(C._43, 72.f);
		ASSERT_EQ(C._44, 64.f);

		// operator *=
		A *= B;
		ASSERT_EQ(A._11, 88.f);
		ASSERT_EQ(A._12, 134.f);
		ASSERT_EQ(A._13, 91.f);
		ASSERT_EQ(A._14, 145.f);
						 
		ASSERT_EQ(A._21, 106.f);
		ASSERT_EQ(A._22, 178.f);
		ASSERT_EQ(A._23, 168.f);
		ASSERT_EQ(A._24, 164.f);
						 
		ASSERT_EQ(A._31, 120.f);
		ASSERT_EQ(A._32, 200.f);
		ASSERT_EQ(A._33, 182.f);
		ASSERT_EQ(A._34, 208.f);
						 
		ASSERT_EQ(A._41, 62.f);
		ASSERT_EQ(A._42, 95.f);
		ASSERT_EQ(A._43, 72.f);
		ASSERT_EQ(A._44, 64.f);
	}

	TEST(Matrix4Test, AdditionTest)
	{
		Matrix4 A{ 9.f, 2.f, 1.f, 9.f,
				5.f, 5.f, 7.f, 8.f,
				9.f, 7.f, 5.f, 10.f,
				1.f, 1.f, 2.f, 7.f };
		Matrix4 B{ 2.f, 3.f, 1.f, 9.f,
				1.f, 4.f, 9.f, 6.f,
				5.f, 9.f, 10.f, 7.f,
				7.f, 10.f, 6.f, 5.f };
		// operator +
		Matrix4 C = A + B;
		ASSERT_EQ(C._11, 11.f);
		ASSERT_EQ(C._12, 5.f);
		ASSERT_EQ(C._13, 2.f);
		ASSERT_EQ(C._14, 18.f);

		ASSERT_EQ(C._21, 6.f);
		ASSERT_EQ(C._22, 9.f);
		ASSERT_EQ(C._23, 16.f);
		ASSERT_EQ(C._24, 14.f);

		ASSERT_EQ(C._31, 14.f);
		ASSERT_EQ(C._32, 16.f);
		ASSERT_EQ(C._33, 15.f);
		ASSERT_EQ(C._34, 17.f);

		ASSERT_EQ(C._41, 8.f);
		ASSERT_EQ(C._42, 11.f);
		ASSERT_EQ(C._43, 8.f);
		ASSERT_EQ(C._44, 12.f);
		// operator +=
		A += B;
		ASSERT_EQ(A._11, 11.f);
		ASSERT_EQ(A._12, 5.f);
		ASSERT_EQ(A._13, 2.f);
		ASSERT_EQ(A._14, 18.f);
						 
		ASSERT_EQ(A._21, 6.f);
		ASSERT_EQ(A._22, 9.f);
		ASSERT_EQ(A._23, 16.f);
		ASSERT_EQ(A._24, 14.f);
						 
		ASSERT_EQ(A._31, 14.f);
		ASSERT_EQ(A._32, 16.f);
		ASSERT_EQ(A._33, 15.f);
		ASSERT_EQ(A._34, 17.f);
						 
		ASSERT_EQ(A._41, 8.f);
		ASSERT_EQ(A._42, 11.f);
		ASSERT_EQ(A._43, 8.f);
		ASSERT_EQ(A._44, 12.f);
	}

	TEST(Matrix4Test, SubtractionTest)
	{
		Matrix4 A{ 9.f, 2.f, 1.f, 9.f,
				5.f, 5.f, 7.f, 8.f,
				9.f, 7.f, 5.f, 10.f,
				1.f, 1.f, 2.f, 7.f };
		Matrix4 B{ 2.f, 3.f, 1.f, 9.f,
				1.f, 4.f, 9.f, 6.f,
				5.f, 9.f, 10.f, 7.f,
				7.f, 10.f, 6.f, 5.f };
		// operator -
		Matrix4 C = A - B;
		ASSERT_EQ(C._11, 7.f);
		ASSERT_EQ(C._12, -1.f);
		ASSERT_EQ(C._13, 0.f);
		ASSERT_EQ(C._14, 0.f);

		ASSERT_EQ(C._21, 4.f);
		ASSERT_EQ(C._22, 1.f);
		ASSERT_EQ(C._23, -2.f);
		ASSERT_EQ(C._24, 2.f);

		ASSERT_EQ(C._31, 4.f);
		ASSERT_EQ(C._32, -2.f);
		ASSERT_EQ(C._33, -5.f);
		ASSERT_EQ(C._34, 3.f);

		ASSERT_EQ(C._41, -6.f);
		ASSERT_EQ(C._42, -9.f);
		ASSERT_EQ(C._43, -4.f);
		ASSERT_EQ(C._44, 2.f);

		// operator -=
		A -= B;
		ASSERT_EQ(A._11, 7.f);
		ASSERT_EQ(A._12, -1.f);
		ASSERT_EQ(A._13, 0.f);
		ASSERT_EQ(A._14, 0.f);
						 
		ASSERT_EQ(A._21, 4.f);
		ASSERT_EQ(A._22, 1.f);
		ASSERT_EQ(A._23, -2.f);
		ASSERT_EQ(A._24, 2.f);
						 
		ASSERT_EQ(A._31, 4.f);
		ASSERT_EQ(A._32, -2.f);
		ASSERT_EQ(A._33, -5.f);
		ASSERT_EQ(A._34, 3.f);
						 
		ASSERT_EQ(A._41, -6.f);
		ASSERT_EQ(A._42, -9.f);
		ASSERT_EQ(A._43, -4.f);
		ASSERT_EQ(A._44, 2.f);
	}

	TEST(Matrix4Test, TransformScalesBeforeRotating)
	{
		constexpr float tolerance = 0.00001f;
		const Vector3 translation{ 10.0f, 20.0f, 30.0f };
		const Vector3 scale{ 2.0f, 3.0f, 4.0f };
		const Quaternion rotation = Quaternion::RotationAxis({ 1.0f, 2.0f, 3.0f }, 0.75f);

		const Matrix4 result = Matrix4::Transform(translation, rotation, scale);
		const Matrix4 expected = Matrix4::Scaling(scale) * Matrix4::RotationQuaternion(rotation) * Matrix4::Translation(translation);

		for (const Vector3& point : { Vector3::Zero, Vector3::XAxis, Vector3::YAxis, Vector3::ZAxis })
		{
			const Vector3 actualPoint = TransformCoord(point, result);
			const Vector3 expectedPoint = TransformCoord(point, expected);
			ASSERT_NEAR(actualPoint.x, expectedPoint.x, tolerance);
			ASSERT_NEAR(actualPoint.y, expectedPoint.y, tolerance);
			ASSERT_NEAR(actualPoint.z, expectedPoint.z, tolerance);
		}
	}

	TEST(Matrix4Test, TransformKeepsUniformScaleWhenRotated)
	{
		constexpr float tolerance = 0.00001f;
		const Quaternion rotation = Quaternion::RotationAxis(Vector3::ZAxis, Constants::HalfPi);
		const Matrix4 result = Matrix4::Transform(Vector3::Zero, rotation, { 2.0f, 2.0f, 2.0f });

		ASSERT_NEAR(Magnitude(TransformNormal(Vector3::XAxis, result)), 2.0f, tolerance);
		ASSERT_NEAR(Magnitude(TransformNormal(Vector3::YAxis, result)), 2.0f, tolerance);
		ASSERT_NEAR(Magnitude(TransformNormal(Vector3::ZAxis, result)), 2.0f, tolerance);
	}

	// Matrices are copied as raw bytes to the constant buffers of the shaders.
	static_assert(sizeof(Matrix3) == 9 * sizeof(float) && std::is_trivially_copyable_v<Matrix3>);
	static_assert(sizeof(Matrix4) == 16 * sizeof(float) && std::is_trivially_copyable_v<Matrix4>);
	// A list with missing values must not compile.
	static_assert(!std::is_constructible_v<Matrix3, float>);
	static_assert(!std::is_constructible_v<Matrix4, float>);

	TEST(Matrix4Test, ConstructorFillsRowByRow)
	{
		const Matrix3 matrix3{ 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f };
		for (size_t i = 0; i < matrix3.v.size(); ++i)
		{
			ASSERT_EQ((&matrix3._11)[i], static_cast<float>(i + 1));
		}

		const Matrix4 matrix4{ 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f, 10.f, 11.f, 12.f, 13.f, 14.f, 15.f, 16.f };
		for (size_t i = 0; i < matrix4.v.size(); ++i)
		{
			ASSERT_EQ((&matrix4._11)[i], static_cast<float>(i + 1));
		}
	}

	TEST(Matrix4Test, EmptyBracesAreZero)
	{
		const Matrix4 empty{};
		ASSERT_TRUE(empty == Matrix4::Zero);
		ASSERT_EQ(empty._11, 0.f);
		ASSERT_EQ(empty._44, 0.f);
	}

	TEST(Matrix4Test, MultiplyByScalarKeepsTheOriginal)
	{
		const Matrix4 original{ 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f, 10.f, 11.f, 12.f, 13.f, 14.f, 15.f, 16.f };
		Matrix4 matrix = original;
		const Matrix4 result = matrix * 2.f;

		ASSERT_TRUE(matrix == original);
		for (size_t i = 0; i < result.v.size(); ++i)
		{
			ASSERT_EQ((&result._11)[i], (&original._11)[i] * 2.f);
		}
	}
}

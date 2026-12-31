#include "pch.h"
#include <gtest/gtest.h>

using namespace Omega::Math;

namespace MathTest
{


	TEST(EngineMathTest, LerpFloatTest)
	{
		constexpr float a{ 0.0f };
		constexpr float b{ 10.0f };
		constexpr float t{ 0.5f };
		ASSERT_EQ(Lerp(a, b, t), 5.0f);
	}

	TEST(EngineMathTest, LerpIntegerTest) {
		constexpr int a{ 0 };
		constexpr int b{ 10 };
		constexpr float t{ 0.5f };
		ASSERT_EQ(Lerp(a, b, t), 0);
	}

	TEST(EngineMathTest, LerpVector3Test) {
		const Vector3 a(0.0f, 0.0f, 0.0f);
		const Vector3 b(1.0f, 1.0f, 1.0f);
		constexpr float t{ 0.5f };
		const Vector3& result = Lerp(a, b, t);
		ASSERT_EQ(result.x, 0.5f);
		ASSERT_EQ(result.y, 0.5f);
		ASSERT_EQ(result.z, 0.5f);
	}

	TEST(EngineMathTest, InverseLerpFloats) {
		constexpr float a{ 0.0f };
		constexpr float b{ 10.0f };
		constexpr float time{ 5.0f };
		ASSERT_EQ(InverseLerp(a, b, time), 0.5f);
	}

	TEST(EngineMathTest, Radian2DegreeTest)
	{
		constexpr float degree = Rad2deg(9.f);
		ASSERT_EQ(degree, 515.662415f);
	}

	TEST(EngineMathTest, DotTest)
	{
		const Vector3 a{ 3.f,5.f,4.f };
		const Vector3 b{ 2.f,7.f,5.f };
		const float res = Dot(a, b);
		ASSERT_EQ(res, 61.f);
	}

	TEST(EngineMathTest, CrossTest)
	{
		const Vector3 a{ 3.0f, 5.0f, 4.0f };
		const Vector3 b{ 2.0f, 7.0f, 5.0f };
		const Vector3 res = Cross(a, b);
		ASSERT_EQ(res.x, -3.0f);
		ASSERT_EQ(res.y, -7.0f);
		ASSERT_EQ(res.z, 11.0f);
	}

	TEST(EngineMathTest, MagnitudeTest)
	{
		const Vector3 a{ 2.f,5.f,4.f };
		const float mag = Magnitude(a);
		ASSERT_EQ(mag, 6.70820379f);
	}

	TEST(EngineMathTest, MagnitudeSqrTest)
	{
		const Vector3 a{ 2.f,5.f,4.f };
		const float mag = MagnitudeSqr(a);
		ASSERT_EQ(mag, 45.f);
	}

	TEST(EngineMathTest, NormalizeTest)
	{
		const Vector3 a{ 2.f,5.f,4.f };
		const Vector3 b = Normalize(a);
		ASSERT_EQ(b.x, 0.29814240f);
		ASSERT_EQ(b.y, 0.745356023f);
		ASSERT_EQ(b.z, 0.596284807f);
	}

	TEST(EngineMathTest, TransposeTest)
	{
		const Matrix4 originalMatrix = { 1.f, 2.f, 3.f, 4.f,
								  5.f, 6.f, 7.f, 8.f,
								  9.f, 10.f, 11.f, 12.f,
								  13.f, 14.f, 15.f, 16.f };
		const Matrix4 matrixTransposed = Transpose(originalMatrix);
		ASSERT_EQ(matrixTransposed._11, 1.f);
		ASSERT_EQ(matrixTransposed._12, 5.f);
		ASSERT_EQ(matrixTransposed._13, 9.f);
		ASSERT_EQ(matrixTransposed._14, 13.f);

		ASSERT_EQ(matrixTransposed._21, 2.f);
		ASSERT_EQ(matrixTransposed._22, 6.f);
		ASSERT_EQ(matrixTransposed._23, 10.f);
		ASSERT_EQ(matrixTransposed._24, 14.f);

		ASSERT_EQ(matrixTransposed._31, 3.f);
		ASSERT_EQ(matrixTransposed._32, 7.f);
		ASSERT_EQ(matrixTransposed._33, 11.f);
		ASSERT_EQ(matrixTransposed._34, 15.f);

		ASSERT_EQ(matrixTransposed._41, 4.f);
		ASSERT_EQ(matrixTransposed._42, 8.f);
		ASSERT_EQ(matrixTransposed._43, 12.f);
		ASSERT_EQ(matrixTransposed._44, 16.f);
	}

	TEST(EngineMathTest, DeterminantTest)
	{
		const Matrix4 matrix{ 1.f, 0.f, 2.f, -1.f,
					3.f, 0.f, 0.f, 5.f,
					2.f, 1.f, 4.f, -3.f,
					1.f, 0.f, 5.f, 0.f };
		const float det = Determinant(matrix);
		ASSERT_EQ(det, 30.f);
	}

	TEST(EngineMathTest, InverseMatrixTest)
	{
		/*
			actual:
			3 7 3 6
			7 1 9 9
			9 8 3 6
			6 8 2 10

			expected:
			-19/94	1/94	15/94	3/188
			10/47	-3/47	2/47	-9/94
			193/846	23/282	1/846	-119/564
			-40/423	4/141	-55/423	59/282
		*/
		const Matrix4 matrix{ 3.f, 7.f, 3.f, 6.f,
						7.f, 1.f, 9.f, 9.f,
						9.f, 8.f, 3.f, 6.f,
						6.f, 8.f, 2.f, 10.f };
		const Matrix4 inverseResult = Inverse(matrix);
		ASSERT_EQ(inverseResult._11, -0.202127665f);
		ASSERT_EQ(inverseResult._12, 0.0106382975f);
		ASSERT_EQ(inverseResult._13, 0.159574464f);
		ASSERT_EQ(inverseResult._14, 0.0159574468f);

		ASSERT_EQ(inverseResult._21, 0.212765962f);
		ASSERT_EQ(inverseResult._22, -0.0638297871f);
		ASSERT_EQ(inverseResult._23, 0.0425531901f);
		ASSERT_EQ(inverseResult._24, -0.0957446843f);

		ASSERT_EQ(inverseResult._31, 0.228132382f);
		ASSERT_EQ(inverseResult._32, 0.0815602839f);
		ASSERT_EQ(inverseResult._33, 0.00118203310f);
		ASSERT_EQ(inverseResult._34, -0.210992903f);

		ASSERT_EQ(inverseResult._41, -0.0945626497f);
		ASSERT_EQ(inverseResult._42, 0.0283687934f);
		ASSERT_EQ(inverseResult._43, -0.130023643f);
		ASSERT_EQ(inverseResult._44, 0.209219858f);
	}

	TEST(EngineMathTest, IsContainedAABBChecksEveryAxis)
	{
		const AABB aabb{ { 1.0f, 2.0f, 3.0f }, { 1.0f, 2.0f, 3.0f } };

		ASSERT_TRUE(IsContained(aabb.center, aabb));
		ASSERT_TRUE(IsContained(aabb.Min(), aabb));
		ASSERT_TRUE(IsContained(aabb.Max(), aabb));

		ASSERT_FALSE(IsContained({ -0.5f, 2.0f, 3.0f }, aabb));
		ASSERT_FALSE(IsContained({ 2.5f, 2.0f, 3.0f }, aabb));
		ASSERT_FALSE(IsContained({ 1.0f, -0.5f, 3.0f }, aabb));
		ASSERT_FALSE(IsContained({ 1.0f, 4.5f, 3.0f }, aabb));
		ASSERT_FALSE(IsContained({ 1.0f, 2.0f, -0.5f }, aabb));
		ASSERT_FALSE(IsContained({ 1.0f, 2.0f, 6.5f }, aabb));
	}

	TEST(EngineMathTest, IsContainedAABBAcceptsYAboveMaxZ)
	{
		const AABB aabb{ Vector3::Zero, { 1.0f, 5.0f, 1.0f } };
		ASSERT_TRUE(IsContained({ 0.0f, 3.0f, 0.0f }, aabb));
	}

	TEST(EngineMathTest, IsContainedOBBRejectsPointBeyondZ)
	{
		const OBB obb{ Quaternion::Identity, Vector3::Zero, Vector3::One };
		ASSERT_TRUE(IsContained({ 0.0f, 0.0f, 0.5f }, obb));
		ASSERT_FALSE(IsContained({ 0.0f, 0.0f, 5.0f }, obb));
	}
}

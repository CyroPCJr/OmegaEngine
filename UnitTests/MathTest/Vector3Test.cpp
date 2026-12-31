#include "pch.h"
#include <gtest/gtest.h>

using namespace Omega::Math;

namespace MathTest
{

	TEST(Vector3Test, TestStatics)
	{
		const Vector3 zero = Vector3::Zero;
		ASSERT_EQ(zero.x, 0.0f);
		ASSERT_EQ(zero.y, 0.0f);
		ASSERT_EQ(zero.z, 0.0f);

		const Vector3 one = Vector3::One;
		ASSERT_EQ(one.x, 1.0f);
		ASSERT_EQ(one.y, 1.0f);
		ASSERT_EQ(one.z, 1.0f);

		const Vector3 XAxis = Vector3::XAxis;
		ASSERT_EQ(XAxis.x, 1.0f);
		ASSERT_EQ(XAxis.y, 0.0f);
		ASSERT_EQ(XAxis.z, 0.0f);

		const Vector3 YAxis = Vector3::YAxis;
		ASSERT_EQ(YAxis.x, 0.0f);
		ASSERT_EQ(YAxis.y, 1.0f);
		ASSERT_EQ(YAxis.z, 0.0f);

		const Vector3 ZAxis = Vector3::ZAxis;
		ASSERT_EQ(ZAxis.x, 0.0f);
		ASSERT_EQ(ZAxis.y, 0.0f);
		ASSERT_EQ(ZAxis.z, 1.0f);
	}

	TEST(Vector3Test, TestAdditions)
	{
		// operator +
		const Vector3 a{ 1.0f, 2.0f, 3.0f };
		Vector3 b{ 4.0f, 5.0f, 6.0f };
		const Vector3 c = a + b;
		ASSERT_EQ(c.x, 5.0f);
		ASSERT_EQ(c.y, 7.0f);
		ASSERT_EQ(c.z, 9.0f);

		// operator +=
		b += a;
		ASSERT_EQ(b.x, 5.0f);
		ASSERT_EQ(b.y, 7.0f);
		ASSERT_EQ(b.z, 9.0f);
	}

	TEST(Vector3Test, TestSubraction)
	{
		// operator -
		Vector3 a{ 1.0f, 2.0f, 3.0f };
		const Vector3 b{ 4.0f, 5.0f, 6.0f };
		const Vector3 c = a - b;
		ASSERT_EQ(c.x, -3.0f);
		ASSERT_EQ(c.y, -3.0f);
		ASSERT_EQ(c.z, -3.0f);

		// operator -=
		a -= b;
		ASSERT_EQ(a.x, -3.0f);
		ASSERT_EQ(a.y, -3.0f);
		ASSERT_EQ(a.z, -3.0f);

	}

	TEST(Vector3Test, TestMultiplication)
	{
		// operator *
		Vector3 a{ 1.0f, 2.0f, 3.0f };
		const Vector3 b{ 4.0f, 5.0f, 6.0f };
		const Vector3 c = a * b;
		ASSERT_EQ(c.x, 4.0f);
		ASSERT_EQ(c.y, 10.0f);
		ASSERT_EQ(c.z, 18.0f);

		const Vector3 result = a * 2.0f;
		ASSERT_EQ(result.x, 2.0f);
		ASSERT_EQ(result.y, 4.0f);
		ASSERT_EQ(result.z, 6.0f);

		// operator *=
		a *= b;
		ASSERT_EQ(c.x, 4.0f);
		ASSERT_EQ(c.y, 10.0f);
		ASSERT_EQ(c.z, 18.0f);
	}

	TEST(Vector3Test, TestDivision)
	{
		// operator / 
		Vector3 a{ 1.0f, 2.0f, 3.0f };
		const Vector3 b{ 4.0f, 5.0f, 6.0f };
		const Vector3 c = a / b;
		ASSERT_EQ(c.x, 0.25f);
		ASSERT_EQ(c.y, 0.4f);
		ASSERT_EQ(c.z, 0.5f);

		const Vector3 result = a / 1.f;
		ASSERT_EQ(result.x, 1.f);
		ASSERT_EQ(result.y, 2.f);
		ASSERT_EQ(result.z, 3.f);

		// operator /=
		a /= b;
		ASSERT_EQ(a.x, 0.25f);
		ASSERT_EQ(a.y, 0.4f);
		ASSERT_EQ(a.z, 0.5f);
	}

}

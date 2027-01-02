#include "pch.h"
#include <gtest/gtest.h>
#include <Math/Inc/RandomHelper.h>

using namespace Omega::Math;

namespace MathTest
{
	// The ranges of x and y do not overlap, so a swapped limit always shows
	constexpr Vector2 kMin{ -20.0f, 100.0f };
	constexpr Vector2 kMax{ -10.0f, 200.0f };

	void ExpectInside(const Vector2& value)
	{
		EXPECT_GE(value.x, kMin.x);
		EXPECT_LE(value.x, kMax.x);
		EXPECT_GE(value.y, kMin.y);
		EXPECT_LE(value.y, kMax.y);
	}

	TEST(RandomTest, Vector2StaysBetweenItsLimits)
	{
		RandomHelper helper;
		for (int i = 0; i < 100; ++i)
		{
			ExpectInside(Random::RandomVector2(kMin, kMax));
			ExpectInside(helper.RandomVector2(kMin, kMax));
		}
	}

	TEST(RandomTest, IntReachesBothLimits)
	{
		std::array<int, 3> counts{};
		for (int i = 0; i < 1000; ++i)
		{
			const int value = Random::RandomInt(-1, 1);
			ASSERT_GE(value, -1);
			ASSERT_LE(value, 1);
			++counts[static_cast<size_t>(value + 1)];
		}
		for (const int count : counts)
		{
			EXPECT_GT(count, 0);
		}
	}
}

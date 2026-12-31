#include <Graphics/Inc/Easing.h>
#include <gtest/gtest.h>

using namespace Omega::Graphics;

namespace GraphicsTest
{
	using Function = float (*)(float);

	constexpr Function FUNCTIONS[] =
	{
		Linear, EaseInQuad, EaseOutQuad, EaseInOutQuad, EaseInCubic, EaseOutCubic, EaseInOutCubic,
		EaseInQuart, easeOutQuart, easeInOutQuart, EaseInQuint, EaseOutQuint, EaseInOutQuint
	};

	TEST(EasingTest, GoesFromZeroToOneWithoutGoingBack)
	{
		for (size_t i = 0; i < std::size(FUNCTIONS); ++i)
		{
			SCOPED_TRACE(i);
			EXPECT_NEAR(FUNCTIONS[i](0.0f), 0.0f, 0.0001f);
			EXPECT_NEAR(FUNCTIONS[i](1.0f), 1.0f, 0.0001f);
			float last = 0.0f;
			for (int step = 1; step <= 100; ++step)
			{
				const float value = FUNCTIONS[i](static_cast<float>(step) / 100.0f);
				EXPECT_GE(value, last - 0.0001f) << "step " << step;
				EXPECT_LE(value - last, 0.06f) << "jump at step " << step;
				last = value;
			}
		}
	}

	TEST(EasingTest, OutMirrorsIn)
	{
		for (const float time : { 0.0f, 0.2f, 0.5f, 0.7f, 1.0f })
		{
			EXPECT_NEAR(EaseOutCubic(time), 1.0f - EaseInCubic(1.0f - time), 0.0001f);
			EXPECT_NEAR(easeOutQuart(time), 1.0f - EaseInQuart(1.0f - time), 0.0001f);
			EXPECT_NEAR(EaseOutQuint(time), 1.0f - EaseInQuint(1.0f - time), 0.0001f);
		}
	}
}

#include <Core/Inc/Core.h>
#include <Graphics/Inc/AnimationBuilder.h>
#include <Graphics/Inc/AnimationIO.h>
#include <gtest/gtest.h>

using namespace Omega;
using namespace Omega::Graphics;

namespace GraphicsTest
{
	constexpr float kTolerance = 0.00001f;

	// Writes the animation to a file and reads it back.
	Animation WriteAndRead(const Animation& animation)
	{
		// CTest can run the tests at the same time, so each one has its own file.
		const std::string testName = testing::UnitTest::GetInstance()->current_test_info()->name();
		const auto path = std::filesystem::temp_directory_path() / ("OmegaAnimationIOTest" + testName + ".animset");

		FILE* file = Core::FileOpen(path, "w");
		EXPECT_NE(file, nullptr);
		if (!file) return {};
		AnimationIO::Write(file, animation);
		fclose(file);

		Animation result;
		file = Core::FileOpen(path, "r");
		EXPECT_NE(file, nullptr);
		if (!file) return {};
		EXPECT_TRUE(AnimationIO::Read(file, result));
		fclose(file);

		std::filesystem::remove(path);
		return result;
	}

	TEST(AnimationIOTest, KeepsTheWholeRotation)
	{
		const std::array rotations
		{
			Math::Quaternion::RotationAxis({ 1.0f, 2.0f, 3.0f }, 2.0f),
			Math::Quaternion::RotationAxis(Math::Vector3::YAxis, Math::Constants::Pi), // w is almost zero
			-Math::Quaternion::RotationAxis(Math::Vector3::XAxis, 1.0f), // w is negative
		};

		AnimationBuilder builder;
		for (size_t i = 0; i < rotations.size(); ++i)
		{
			builder.AddRotationKey(rotations[i], static_cast<float>(i));
		}
		const Animation result = WriteAndRead(builder.GetAnimation());

		for (size_t i = 0; i < rotations.size(); ++i)
		{
			const Math::Quaternion rotation = result.GetRotationOptimized(static_cast<float>(i));
			// q and -q are the same rotation
			EXPECT_NEAR(std::abs(Math::Dot(rotation, rotations[i])), 1.0f, kTolerance) << "key " << i;
		}
	}

	TEST(AnimationIOTest, KeepsPositionAndScaleAfterRotations)
	{
		AnimationBuilder builder;
		builder.AddPositionKey({ 1.0f, -2.0f, 3.0f }, 0.0f);
		builder.AddRotationKey(Math::Quaternion::RotationAxis(Math::Vector3::ZAxis, 2.0f), 0.0f);
		builder.AddScaleKey({ 4.0f, 5.0f, 6.0f }, 0.0f);
		const Animation result = WriteAndRead(builder.GetAnimation());

		const Math::Vector3 position = result.GetPositionOptimized(0.0f);
		EXPECT_NEAR(position.x, 1.0f, kTolerance);
		EXPECT_NEAR(position.y, -2.0f, kTolerance);
		EXPECT_NEAR(position.z, 3.0f, kTolerance);

		const Math::Vector3 scale = result.GetScaleOptimized(0.0f);
		EXPECT_NEAR(scale.x, 4.0f, kTolerance);
		EXPECT_NEAR(scale.y, 5.0f, kTolerance);
		EXPECT_NEAR(scale.z, 6.0f, kTolerance);
	}
}

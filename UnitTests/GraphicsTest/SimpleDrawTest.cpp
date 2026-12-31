#include <Graphics/Inc/SimpleDraw.h>
#include <gtest/gtest.h>

using namespace Omega::Graphics;
using namespace Omega::Math;

namespace GraphicsTest
{
	class SimpleDrawTest : public ::testing::Test
	{
	protected:
		void SetUp() override { SimpleDraw::InitializeBuffers(3000); }
		void TearDown() override { SimpleDraw::TerminateBuffers(); }

		// Clockwise triangles are the visible ones, so the volume is positive when all of them face out.
		// The sum of their areas, as vectors, is zero only when the surface is closed.
		static void ExpectClosedSolid(float volume, float tolerance)
		{
			const auto faces = SimpleDraw::GetFaceVertices();
			ASSERT_FALSE(faces.empty());
			Vector3 area = Vector3::Zero;
			float actualVolume = 0.0f;
			for (size_t i = 0; i < faces.size(); i += 3)
			{
				const Vector3 normal = Cross(faces[i + 1].position - faces[i].position, faces[i + 2].position - faces[i].position) * 0.5f;
				area += normal;
				actualVolume += Dot(faces[i].position, normal) / 3.0f;
			}
			EXPECT_NEAR(Magnitude(area), 0.0f, 0.001f);
			EXPECT_NEAR(actualVolume, volume, tolerance);
		}
	};

	// With 16 sides, the base has 97.45% of the area of a circle
	constexpr float BASE_AREA = 3.0614675f;

	TEST_F(SimpleDrawTest, KeepsTheFaces)
	{
		SimpleDraw::AddFace(Vector3::XAxis, Vector3::YAxis, Vector3::ZAxis, Colors::Red);
		const auto faces = SimpleDraw::GetFaceVertices();
		ASSERT_EQ(faces.size(), 3u);
		EXPECT_EQ(faces[1].position.y, 1.0f);

		SimpleDraw::ClearBuffers();
		EXPECT_TRUE(SimpleDraw::GetFaceVertices().empty());
	}

	TEST_F(SimpleDrawTest, IgnoresTheFacesThatDoNotFit)
	{
		for (int i = 0; i < 1001; ++i)
		{
			SimpleDraw::AddFace(Vector3::XAxis, Vector3::YAxis, Vector3::ZAxis, Colors::Red);
		}
		EXPECT_EQ(SimpleDraw::GetFaceVertices().size(), 3000u);
	}

	TEST_F(SimpleDrawTest, LinesAddedAfterDrawingStayForTheNextFrame)
	{
		SimpleDraw::AddLine(Vector3::Zero, Vector3::XAxis, Colors::Red);
		SimpleDraw::ClearBuffers(); // as Render does
		SimpleDraw::AddLine(Vector3::Zero, Vector3::YAxis, Colors::Red);
		SimpleDraw::ClearUndrawnBuffers();
		EXPECT_EQ(SimpleDraw::GetLineVertices().size(), 2u);

		// In this frame, nothing draws them
		SimpleDraw::ClearUndrawnBuffers();
		EXPECT_TRUE(SimpleDraw::GetLineVertices().empty());
	}

	TEST_F(SimpleDrawTest, FilledCylinderIsClosed)
	{
		for (const Vector3& direction : { Vector3::XAxis, Vector3::YAxis, -Vector3::YAxis, Vector3{ 1.0f, 2.0f, 3.0f } })
		{
			SCOPED_TRACE(testing::Message() << direction.x << ", " << direction.y);
			SimpleDraw::ClearBuffers();
			SimpleDraw::AddCylinder({ 1.0f, 2.0f, 3.0f }, direction, 2.0f, 1.0f, Colors::Red, true);
			ExpectClosedSolid(BASE_AREA * 2.0f, 0.01f);
		}
	}

	TEST_F(SimpleDrawTest, FilledConeIsClosed)
	{
		SimpleDraw::AddCone(2.0f, 1.0f, Colors::Red, true);
		ExpectClosedSolid(BASE_AREA * 2.0f / 3.0f, 0.01f);

		for (const Vector3& direction : { Vector3::XAxis, Vector3::YAxis, -Vector3::YAxis, Vector3{ 1.0f, 2.0f, 3.0f } })
		{
			SCOPED_TRACE(testing::Message() << direction.x << ", " << direction.y);
			SimpleDraw::ClearBuffers();
			SimpleDraw::AddCone({ 1.0f, 2.0f, 3.0f }, direction, 2.0f, 1.0f, Colors::Red, true);
			ExpectClosedSolid(BASE_AREA * 2.0f / 3.0f, 0.01f);
		}
	}
}

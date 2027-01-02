#include <gtest/gtest.h>
#include <Graphics/Inc/Graphics.h>

using namespace Omega::Graphics;
using namespace Omega::Math;

namespace GraphicsTest
{
	namespace
	{
		constexpr float DISTANCE = 50.0f;
		constexpr uint32_t MAP_SIZE = 1024;

		Camera CreateCamera()
		{
			Camera camera;
			camera.SetAspectRatio(16.0f / 9.0f);
			camera.SetNearPlane(0.1f);
			camera.SetFarPlane(1000.0f);
			camera.SetPosition({ 20.0f, 5.0f, -30.0f });
			camera.SetDirection({ 1.0f, -0.3f, 0.5f });
			return camera;
		}

		void ExpectInside(const Vector3& point, const char* message)
		{
			EXPECT_LE(std::abs(point.x), 1.001f) << message;
			EXPECT_LE(std::abs(point.y), 1.001f) << message;
			EXPECT_GE(point.z, -0.001f) << message;
			EXPECT_LE(point.z, 1.001f) << message;
		}
	}

	TEST(ShadowCameraTest, CoversWhatTheCameraSees)
	{
		Camera camera = CreateCamera();
		for (const float fov : { 30.0f, 60.0f, 120.0f })
		{
			camera.SetFov(fov * Constants::DegToRad);
			Camera cut = camera;
			cut.SetFarPlane(DISTANCE);
			const Matrix4 toWorld = Inverse(cut.GetViewMatrix() * cut.GetPerspectiveMatrix());
			// Also straight down and up, where the Y axis does not help to find the right side
			for (const Vector3& direction : { Vector3{ 2.0f, -3.0f, 1.0f }, Vector3{ 0.0f, -1.0f, 0.0f }, Vector3{ 0.0f, 1.0f, 0.0f } })
			{
				const Matrix4 viewProjection = ShadowCamera(camera, direction, DISTANCE, MAP_SIZE).GetViewProjection();
				for (int i = 0; i < 8; ++i)
				{
					const Vector3 corner{ i & 1 ? 1.0f : -1.0f, i & 2 ? 1.0f : -1.0f, i & 4 ? 1.0f : 0.0f };
					// One pixel of the map is the step of the camera
					ExpectInside(TransformCoord(TransformCoord(corner, toWorld), viewProjection) * (1.0f - 2.0f / MAP_SIZE), "corner of the view");
				}
			}
		}
	}

	TEST(ShadowCameraTest, DepthGrowsAwayFromTheLight)
	{
		const Vector3 direction = Normalize({ 1.0f, -2.0f, 0.5f });
		const Camera camera = CreateCamera();
		const ShadowCamera shadowCamera(camera, direction, DISTANCE, MAP_SIZE);
		const Matrix4 viewProjection = shadowCamera.GetViewProjection();
		const Vector3 start = TransformCoord(camera.GetPosition(), viewProjection);
		const Vector3 end = TransformCoord(camera.GetPosition() + direction * 3.0f, viewProjection);
		EXPECT_NEAR(end.z - start.z, shadowCamera.GetDepth(3.0f), 1e-4f);
		EXPECT_NEAR(end.x, start.x, 1e-4f);
		EXPECT_NEAR(end.y, start.y, 1e-4f);
	}

	TEST(ShadowCameraTest, MovesInWholePixels)
	{
		Camera camera = CreateCamera();
		const Vector3 direction{ 1.0f, -2.0f, 0.5f };
		const auto getPixel = [&]
		{
			const Vector3 point = TransformCoord({ 25.0f, 0.0f, -20.0f }, ShadowCamera(camera, direction, DISTANCE, MAP_SIZE).GetViewProjection());
			return point * (MAP_SIZE * 0.5f);
		};
		const Vector3 start = getPixel();
		bool moved = false;
		for (int i = 0; i < 20; ++i)
		{
			camera.Strafe(0.037f);
			camera.Yaw(0.01f);
			const Vector3 offset = getPixel() - start;
			EXPECT_NEAR(offset.x, std::round(offset.x), 0.02f);
			EXPECT_NEAR(offset.y, std::round(offset.y), 0.02f);
			moved = moved || std::abs(offset.x) > 0.5f;
		}
		EXPECT_TRUE(moved);
	}

	TEST(ShadowCameraTest, AcceptsOnlyTheBoxesWithShadowsInTheView)
	{
		const Camera camera = CreateCamera();
		ShadowCamera shadowCamera(camera, { 0.0f, -1.0f, 0.0f }, DISTANCE, MAP_SIZE);
		const Vector3 center = camera.GetPosition() + camera.GetDirection() * 20.0f;
		const auto add = [&](const Vector3& offset) { return shadowCamera.AddCaster({ center + offset, Vector3::One }); };
		EXPECT_TRUE(add(Vector3::Zero));
		EXPECT_FALSE(add({ 500.0f, 0.0f, 0.0f }));
		EXPECT_FALSE(add({ 0.0f, 0.0f, -500.0f }));
		EXPECT_FALSE(add({ 0.0f, -500.0f, 0.0f })); // below everything
		EXPECT_TRUE(add({ 0.0f, 500.0f, 0.0f })); // high above, and the map gets space for it
		const Matrix4 viewProjection = shadowCamera.GetViewProjection();
		ExpectInside(TransformCoord(center + Vector3{ 1.0f, 501.0f, 1.0f }, viewProjection), "high box");
		ExpectInside(TransformCoord(center, viewProjection), "center");
	}

	TEST(LocalShadowCameraTest, FacesCoverAllSidesOfAPointLight)
	{
		PointLight light;
		light.position = { 3.0f, -2.0f, 5.0f };
		light.range = 8.0f;
		const Vector3 axes[] = { Vector3::XAxis, -Vector3::XAxis, Vector3::YAxis, -Vector3::YAxis, Vector3::ZAxis, -Vector3::ZAxis };
		for (int face = 0; face < LocalShadowCamera::FACE_COUNT; ++face)
		{
			const LocalShadowCamera shadowCamera(light, face, MAP_SIZE);
			const Matrix4 viewProjection = shadowCamera.GetViewProjection();
			const Vector3 center = light.position + axes[face] * 4.0f;
			const Vector3 point = TransformCoord(center, viewProjection);
			EXPECT_NEAR(point.x, 0.0f, 1e-5f);
			EXPECT_NEAR(point.y, 0.0f, 1e-5f);
			EXPECT_NEAR(center.x * viewProjection._14 + center.y * viewProjection._24 + center.z * viewProjection._34 + viewProjection._44, 0.5f, 1e-5f);

			// The corners of the cube stay inside, with the border of 4 pixels
			const Vector3 side = axes[(face + 2) % 6] * 4.0f;
			const Vector3 otherSide = axes[(face + 4) % 6] * 4.0f;
			const Vector3 corner = TransformCoord(center + side + otherSide, viewProjection);
			ExpectInside(corner, "corner");
			EXPECT_NEAR(std::abs(corner.x), 1.0f - 8.0f / MAP_SIZE, 1e-4f);
			EXPECT_NEAR(std::abs(corner.y), 1.0f - 8.0f / MAP_SIZE, 1e-4f);

			const AABB box = shadowCamera.GetBox();
			EXPECT_TRUE(IsContained(center + side + otherSide, box));
			EXPECT_TRUE(IsContained(light.position + axes[face] * 7.9f, box));
			EXPECT_FALSE(IsContained(light.position - axes[face] * 0.1f, box));
		}
	}

	TEST(LocalShadowCameraTest, CoversTheConeOfASpotLight)
	{
		SpotLight light;
		light.position = { 1.0f, 10.0f, -4.0f };
		light.range = 20.0f;
		for (const Vector3& direction : { Vector3{ 2.0f, -3.0f, 1.0f }, Vector3{ 0.0f, -1.0f, 0.0f } })
		{
			light.direction = direction;
			for (const float angle : { 10.0f * Constants::DegToRad, LocalShadowCamera::MAX_SPOT_ANGLE })
			{
				light.outerAngle = angle;
				const LocalShadowCamera shadowCamera(light, MAP_SIZE);
				const Matrix4 viewProjection = shadowCamera.GetViewProjection();
				const Vector3 look = Normalize(direction);
				const Vector3 right = Normalize(Cross(Vector3::XAxis, look));
				for (int i = 0; i < 8; ++i)
				{
					const Vector3 side = TransformNormal(right, Matrix4::RotationAxis(look, static_cast<float>(i) * Constants::Pi / 4.0f));
					const Vector3 border = light.position + (look * std::cos(angle) + side * std::sin(angle)) * 19.0f;
					ExpectInside(TransformCoord(border, viewProjection), "border of the cone");
					EXPECT_TRUE(IsContained(border, shadowCamera.GetBox()));
				}
			}
		}
	}
}

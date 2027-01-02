#include "Precompiled.h"
#include "ShadowCamera.h"

#include "Camera.h"

using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	// The smallest sphere around the part of the view between the near plane and the distance. Its size does not depend on
	// where the camera is, so the pixels of the depth map also keep their size.
	Sphere GetViewSphere(const Camera& camera, float distance)
	{
		const float nearPlane = camera.GetNearPlane();
		const float farPlane = std::max(std::min(camera.GetFarPlane(), distance), nearPlane);

		// How far the corners of the view are from its center, at one unit from the camera
		const Matrix4 projection = camera.GetPerspectiveMatrix();
		const float cornerSqr = 1.0f / (projection._11 * projection._11) + 1.0f / (projection._22 * projection._22);

		// The center is as far from the near corners as from the far ones, unless it would be after the far plane
		const float center = std::min((nearPlane + farPlane) * 0.5f * (1.0f + cornerSqr), farPlane);
		const float toFar = farPlane - center;
		return { camera.GetPosition() + camera.GetDirection() * center, sqrtf(toFar * toFar + farPlane * farPlane * cornerSqr) };
	}
}

ShadowCamera::ShadowCamera(const Camera& camera, const Vector3& lightDirection, float distance, uint32_t mapSize)
{
	OMEGAASSERT(MagnitudeSqr(lightDirection) > 0.0f, "[ShadowCamera] The light needs a direction.");
	OMEGAASSERT(distance > 0.0f && mapSize > 0, "[ShadowCamera] Invalid distance or size: %.3f, %u", distance, mapSize);

	// Unlike Camera, it can look straight down
	const Vector3 look = Normalize(lightDirection);
	const Vector3 right = Normalize(Cross(Abs(look.y) < 0.99f ? Vector3::YAxis : Vector3::ZAxis, look));
	const Vector3 up = Cross(look, right);
	mView =
	{
		right.x, up.x, look.x, 0.0f,
		right.y, up.y, look.y, 0.0f,
		right.z, up.z, look.z, 0.0f,
		0.0f,    0.0f, 0.0f,   1.0f
	};

	const Sphere sphere = GetViewSphere(camera, distance);
	mRadius = sphere.radius;
	mPixelSize = 2.0f * mRadius / static_cast<float>(mapSize);
	mCenter = TransformNormal(sphere.center, mView);
	mCenter.x = std::floor(mCenter.x / mPixelSize) * mPixelSize;
	mCenter.y = std::floor(mCenter.y / mPixelSize) * mPixelSize;
	mNear = mCenter.z - mRadius;
	mFar = mCenter.z + mRadius;
}

bool ShadowCamera::AddCaster(const AABB& worldBox)
{
	const AABB box = TransformBox(worldBox, mView);
	if (Abs(box.center.x - mCenter.x) > mRadius + box.extend.x
		|| Abs(box.center.y - mCenter.y) > mRadius + box.extend.y
		|| box.center.z - box.extend.z > mFar)
	{
		return false;
	}
	mNear = std::min(mNear, box.center.z - box.extend.z - mPixelSize);
	return true;
}

Matrix4 ShadowCamera::GetViewProjection() const
{
	const float scale = 1.0f / mRadius;
	const float depthScale = 1.0f / (mFar - mNear);
	return mView * Matrix4
	{
		scale,              0.0f,               0.0f,                0.0f,
		0.0f,               scale,              0.0f,                0.0f,
		0.0f,               0.0f,               depthScale,          0.0f,
		-mCenter.x * scale, -mCenter.y * scale, -mNear * depthScale, 1.0f
	};
}

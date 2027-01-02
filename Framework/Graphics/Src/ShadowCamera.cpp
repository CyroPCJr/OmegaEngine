#include "Precompiled.h"
#include "ShadowCamera.h"

#include "Camera.h"
#include "LightTypes.h"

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

	// Only turns. Unlike the view of a Camera, it can look straight down.
	Matrix4 GetLightView(const Vector3& direction)
	{
		const Vector3 look = Normalize(direction);
		const Vector3 right = Normalize(Cross(Abs(look.y) < 0.99f ? Vector3::YAxis : Vector3::ZAxis, look));
		const Vector3 up = Cross(look, right);
		return
		{
			right.x, up.x, look.x, 0.0f,
			right.y, up.y, look.y, 0.0f,
			right.z, up.z, look.z, 0.0f,
			0.0f,    0.0f, 0.0f,   1.0f
		};
	}

	// The map has a border, where the average of the nearest pixels does not leave what the light reaches
	float AddBorder(float halfWidth, uint32_t mapSize)
	{
		constexpr float BORDER = 4.0f; // in pixels, the same as in Standard.fx
		const float size = static_cast<float>(mapSize);
		OMEGAASSERT(size > BORDER * 2.0f, "[LocalShadowCamera] The map is too small: %u", mapSize);
		return halfWidth * size / (size - BORDER * 2.0f);
	}
}

ShadowCamera::ShadowCamera(const Camera& camera, const Vector3& lightDirection, float distance, uint32_t mapSize)
{
	OMEGAASSERT(MagnitudeSqr(lightDirection) > 0.0f, "[ShadowCamera] The light needs a direction.");
	OMEGAASSERT(distance > 0.0f && mapSize > 0, "[ShadowCamera] Invalid distance or size: %.3f, %u", distance, mapSize);

	mView = GetLightView(lightDirection);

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

LocalShadowCamera::LocalShadowCamera(const SpotLight& light, uint32_t mapSize)
	: mView(GetLightView(light.direction))
	, mPosition(light.position)
	, mRange(light.range)
	, mHalfWidth(AddBorder(std::tan(light.outerAngle), mapSize))
{
	OMEGAASSERT(light.range > 0.0f, "[LocalShadowCamera] Invalid range: %.3f", light.range);
	OMEGAASSERT(light.outerAngle > 0.0f && light.outerAngle <= MAX_SPOT_ANGLE, "[LocalShadowCamera] Invalid angle: %.3f", light.outerAngle);
}

LocalShadowCamera::LocalShadowCamera(const PointLight& light, int face, uint32_t mapSize)
	: mPosition(light.position)
	, mRange(light.range)
	, mHalfWidth(AddBorder(1.0f, mapSize))
{
	OMEGAASSERT(light.range > 0.0f, "[LocalShadowCamera] Invalid range: %.3f", light.range);
	OMEGAASSERT(face >= 0 && face < FACE_COUNT, "[LocalShadowCamera] Invalid face: %d", face);
	const Vector3 axes[] = { Vector3::XAxis, Vector3::YAxis, Vector3::ZAxis };
	mView = GetLightView(axes[face / 2] * (face % 2 == 0 ? 1.0f : -1.0f));
}

Matrix4 LocalShadowCamera::GetViewProjection() const
{
	// Dividing everything by the range does not move the points, because w divides it again
	const float scale = 1.0f / mRange;
	const float nearPlane = mRange * 0.001f;
	const float depthScale = mRange / (mRange - nearPlane) * scale;
	const float sideScale = scale / mHalfWidth;
	const Vector3 offset = TransformNormal(mPosition, mView);
	return mView * Matrix4
	{
		sideScale,             0.0f,                  0.0f,                                 0.0f,
		0.0f,                  sideScale,             0.0f,                                 0.0f,
		0.0f,                  0.0f,                  depthScale,                           scale,
		-offset.x * sideScale, -offset.y * sideScale, -(offset.z + nearPlane) * depthScale, -offset.z * scale
	};
}

AABB LocalShadowCamera::GetBox() const
{
	// A pyramid with its top in the light
	const Vector3 right{ mView._11, mView._21, mView._31 };
	const Vector3 up{ mView._12, mView._22, mView._32 };
	const Vector3 look{ mView._13, mView._23, mView._33 };
	const Vector3 end = mPosition + look * mRange;
	const float width = mHalfWidth * mRange;
	const Vector3 extend
	{
		(Abs(right.x) + Abs(up.x)) * width,
		(Abs(right.y) + Abs(up.y)) * width,
		(Abs(right.z) + Abs(up.z)) * width
	};
	const Vector3 low = end - extend;
	const Vector3 high = end + extend;
	return AABB::FromMinMax(
		{ std::min(low.x, mPosition.x), std::min(low.y, mPosition.y), std::min(low.z, mPosition.z) },
		{ std::max(high.x, mPosition.x), std::max(high.y, mPosition.y), std::max(high.z, mPosition.z) });
}

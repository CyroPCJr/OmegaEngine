#pragma once

#include "Common.h"

namespace Omega::Graphics
{
	class Camera;
	struct PointLight;
	struct SpotLight;

	// What a directional light sees, to draw the depth map of the shadows. It covers everything that the camera sees up
	// to a distance. It moves in steps of one pixel of the map, so the borders of the shadows do not shake when the
	// camera moves.
	class ShadowCamera final
	{
	public:
		// The direction can have any length, except zero. The map is a square with this number of pixels in each side.
		ShadowCamera(const Camera& camera, const Math::Vector3& lightDirection, float distance, uint32_t mapSize);

		// Returns false when the shadow of the box cannot reach what the camera sees. Otherwise, it makes sure that the
		// depth map has space for the box, which can be much closer to the light. Call it before GetViewProjection.
		bool AddCaster(const Math::AABB& worldBox);

		Math::Matrix4 GetViewProjection() const;

		// The depth in the map, which goes from 0 to 1, for a distance in the world
		float GetDepth(float worldDistance) const noexcept { return worldDistance / (mFar - mNear); }
		// The size in the world of one pixel of the map
		float GetPixelSize() const noexcept { return mPixelSize; }

	private:
		Math::Matrix4 mView; // only turns, and the position is in the values below
		Math::Vector3 mCenter;
		float mRadius = 0.0f;
		float mPixelSize = 0.0f;
		float mNear = 0.0f;
		float mFar = 0.0f;
	};

	// What a spot light sees, or one of the 6 faces of a cube around a point light, to draw a depth map of its shadows.
	// Standard.fx finds the place of a point in the map with the same math, so that it does not need the matrix.
	class LocalShadowCamera final
	{
	public:
		static constexpr int FACE_COUNT = 6; // +X, -X, +Y, -Y, +Z and -Z
		// A wider cone does not fit in one map
		static constexpr float MAX_SPOT_ANGLE = 80.0f * Math::Constants::DegToRad;

		LocalShadowCamera(const SpotLight& light, uint32_t mapSize);
		LocalShadowCamera(const PointLight& light, int face, uint32_t mapSize);

		// After this matrix, w goes from 0 at the light to 1 at its range
		Math::Matrix4 GetViewProjection() const;
		// Around everything that it sees, in world space
		Math::AABB GetBox() const;

	private:
		Math::Matrix4 mView; // only turns
		Math::Vector3 mPosition;
		float mRange = 0.0f;
		float mHalfWidth = 0.0f; // of the view, at one unit from the light
	};
}

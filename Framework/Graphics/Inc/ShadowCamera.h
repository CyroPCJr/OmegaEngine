#pragma once

#include "Common.h"

namespace Omega::Graphics
{
	class Camera;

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
}

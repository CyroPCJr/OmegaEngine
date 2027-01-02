#pragma once

#include "Colors.h"

namespace Omega::Graphics
{
	// This need to be 16 bytes aligned to be HLSL compliant
	struct DirectionalLight
	{
		// <--      16      -->
		// [direction][padding]
		// [     ambient      ] 
		// [     diffuse      ] 
		// [     specular     ] 
		Math::Vector3 direction;
		float padding;
		Color ambient;
		Color diffuse;
		Color specular;
	};

	// Shines from a point to all sides. The light gets weaker with the distance and ends at the range.
	struct PointLight
	{
		Math::Vector3 position = Math::Vector3::Zero;
		float range = 10.0f;
		Color diffuse{ 1.0f, 1.0f, 1.0f, 1.0f };
		Color specular{ 0.0f, 0.0f, 0.0f, 1.0f };
		bool castShadow = false;
		// Which map of the atlas each face of a cube around the light uses, with SHADOW_MAP_BITS for each face: +X, -X,
		// +Y, -Y, +Z and -Z. The first map is 1, and zero means that the face has no shadows.
		uint32_t shadowMaps = 0;
		float padding[2]{};
	};

	// A point light that shines only in a cone. The angles are in radians and start at the direction, so the whole
	// cone is twice as wide. The light is full up to the inner one and ends at the outer one.
	struct SpotLight
	{
		Math::Vector3 position = Math::Vector3::Zero;
		float range = 10.0f;
		Math::Vector3 direction{ 0.0f, -1.0f, 0.0f };
		float innerAngle = 20.0f * Math::Constants::DegToRad;
		float outerAngle = 30.0f * Math::Constants::DegToRad;
		bool castShadow = false;
		uint32_t shadowMap = 0; // in the atlas. The first one is 1, and zero means that there are no shadows.
		float padding = 0.0f;
		Color diffuse{ 1.0f, 1.0f, 1.0f, 1.0f };
		Color specular{ 0.0f, 0.0f, 0.0f, 1.0f };
	};

	// The constant buffer 6 of the pixel shader in Standard.fx. These lights add to the directional one. Without
	// this buffer, there is only the directional light. castShadow is for the RenderService, which draws the maps and
	// sets their numbers.
	struct LocalLights
	{
		// The same as in Standard.fx
		static constexpr int MAX_COUNT = 8; // of each type
		static constexpr uint32_t SHADOW_ATLAS_SIDE = 4; // in maps
		static constexpr uint32_t MAX_SHADOW_MAPS = SHADOW_ATLAS_SIDE * SHADOW_ATLAS_SIDE;
		static constexpr uint32_t SHADOW_MAP_BITS = 5;

		int pointLightCount = 0;
		int spotLightCount = 0;
		int padding[2]{};
		PointLight pointLights[MAX_COUNT];
		SpotLight spotLights[MAX_COUNT];

		// They return false when there is no space
		bool Add(const PointLight& light) noexcept
		{
			if (pointLightCount >= MAX_COUNT) return false;
			pointLights[pointLightCount++] = light;
			return true;
		}

		bool Add(const SpotLight& light) noexcept
		{
			if (spotLightCount >= MAX_COUNT) return false;
			spotLights[spotLightCount++] = light;
			return true;
		}

		void Clear() noexcept
		{
			pointLightCount = 0;
			spotLightCount = 0;
		}
	};

}
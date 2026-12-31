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
		float padding[3]{};
		Color diffuse{ 1.0f, 1.0f, 1.0f, 1.0f };
		Color specular{ 0.0f, 0.0f, 0.0f, 1.0f };
	};

	// The constant buffer 6 of the pixel shader in Standard.fx. These lights add to the directional one and have no
	// shadows. Without this buffer, there is only the directional light.
	struct LocalLights
	{
		static constexpr int MAX_COUNT = 8; // of each type, the same as in Standard.fx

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
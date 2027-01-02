#pragma once

#include "Component.h"

namespace Omega
{
	class RenderService;
	class TransformComponent;

	// A light that shines in a cone from where the object is, to where its Z axis points, and follows it. The object needs
	// a TransformComponent, and the world needs a RenderService. The scale of the object does not change the light.
	class SpotLightComponent final : public Component
	{
	public:
		META_DERIVED_DECLARE

		void Initialize() override;
		void Terminate() override;

		// In world space
		Graphics::SpotLight GetLight() const;

		Graphics::Color diffuse = Graphics::Colors::White;
		Graphics::Color specular = Graphics::Colors::Black;
		float range = 10.0f;
		// From the Z axis, so the whole cone is twice as wide. The light is full up to the inner one and ends at the outer one.
		float innerDegrees = 20.0f;
		float outerDegrees = 30.0f;
		bool enabled = true;

	private:
		RenderService* mRenderService = nullptr;
		const TransformComponent* mTransform = nullptr;
	};
}

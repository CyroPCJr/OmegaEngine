#pragma once

#include "Component.h"

namespace Omega
{
	class RenderService;
	class TransformComponent;

	// A light that shines to all sides from where the object is, and follows it. The object needs a TransformComponent,
	// and the world needs a RenderService. The scale of the object does not change the light.
	class PointLightComponent final : public Component
	{
	public:
		META_DERIVED_DECLARE

		void Initialize() override;
		void Terminate() override;

		// In world space
		Graphics::PointLight GetLight() const;

		Graphics::Color diffuse = Graphics::Colors::White;
		Graphics::Color specular = Graphics::Colors::Black;
		float range = 10.0f;
		bool enabled = true;
		// Draws the objects again for each side of the light with something in it, so up to 6 times.
		// See RenderService::ShadowSettings.
		bool castShadow = false;

	private:
		RenderService* mRenderService = nullptr;
		const TransformComponent* mTransform = nullptr;
	};
}

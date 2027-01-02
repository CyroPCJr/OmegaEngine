#include "Precompiled.h"
#include "PointLightComponent.h"

#include "GameObject.h"
#include "GameWorld.h"
#include "RenderService.h"
#include "TransformComponent.h"

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

META_DERIVED_BEGIN(PointLightComponent, Component)
	META_FIELD_BEGIN
		META_FIELD(diffuse, "Diffuse")
		META_FIELD(specular, "Specular")
		META_FIELD(range, "Range")
		META_FIELD(enabled, "Enabled")
		META_FIELD(castShadow, "CastShadow")
	META_FIELD_END
META_CLASS_END

void PointLightComponent::Initialize()
{
	const auto* transform = GetOwner().GetComponent<TransformComponent>();
	auto* renderService = GetOwner().GetWorld().GetService<RenderService>();
	OMEGAASSERT(transform != nullptr, "[PointLightComponent] -- The object needs a TransformComponent.");
	OMEGAASSERT(renderService != nullptr, "[PointLightComponent] -- The world needs a RenderService.");
	if (transform == nullptr || renderService == nullptr) return;

	mTransform = transform;
	mRenderService = renderService;
	mRenderService->Register(*this);
}

void PointLightComponent::Terminate()
{
	if (mRenderService == nullptr) return;

	mRenderService->Unregister(*this);
	mRenderService = nullptr;
	mTransform = nullptr;
}

PointLight PointLightComponent::GetLight() const
{
	OMEGAASSERT(mTransform != nullptr, "[PointLightComponent] -- The object is not initialized.");
	return { mTransform->GetWorldPosition(), range, diffuse, specular, castShadow };
}

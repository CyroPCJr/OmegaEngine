#include "Precompiled.h"
#include "SpotLightComponent.h"

#include "GameObject.h"
#include "GameWorld.h"
#include "RenderService.h"
#include "TransformComponent.h"

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

META_DERIVED_BEGIN(SpotLightComponent, Component)
	META_FIELD_BEGIN
		META_FIELD(diffuse, "Diffuse")
		META_FIELD(specular, "Specular")
		META_FIELD(range, "Range")
		META_FIELD(innerDegrees, "InnerDegree")
		META_FIELD(outerDegrees, "OuterDegree")
		META_FIELD(enabled, "Enabled")
		META_FIELD(castShadow, "CastShadow")
	META_FIELD_END
META_CLASS_END

void SpotLightComponent::Initialize()
{
	const auto* transform = GetOwner().GetComponent<TransformComponent>();
	auto* renderService = GetOwner().GetWorld().GetService<RenderService>();
	OMEGAASSERT(transform != nullptr, "[SpotLightComponent] -- The object needs a TransformComponent.");
	OMEGAASSERT(renderService != nullptr, "[SpotLightComponent] -- The world needs a RenderService.");
	if (transform == nullptr || renderService == nullptr) return;

	mTransform = transform;
	mRenderService = renderService;
	mRenderService->Register(*this);
}

void SpotLightComponent::Terminate()
{
	if (mRenderService == nullptr) return;

	mRenderService->Unregister(*this);
	mRenderService = nullptr;
	mTransform = nullptr;
}

SpotLight SpotLightComponent::GetLight() const
{
	OMEGAASSERT(mTransform != nullptr, "[SpotLightComponent] -- The object is not initialized.");
	const Matrix4 world = mTransform->GetWorldMatrix();
	SpotLight light;
	light.position = GetTranslation(world);
	light.range = range;
	light.direction = Normalize({ world._31, world._32, world._33 }); // where the Z axis goes
	light.innerAngle = innerDegrees * Constants::DegToRad;
	light.outerAngle = outerDegrees * Constants::DegToRad;
	light.diffuse = diffuse;
	light.specular = specular;
	light.castShadow = castShadow;
	return light;
}

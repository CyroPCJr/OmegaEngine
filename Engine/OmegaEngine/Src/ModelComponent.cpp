#include "Precompiled.h"
#include "ModelComponent.h"

#include "GameObject.h"
#include "GameWorld.h"
#include "RenderService.h"
#include "TransformComponent.h"

using namespace Omega;

META_DERIVED_BEGIN(ModelComponent, Component)
	META_FIELD_BEGIN
		META_FIELD(fileName, "FileName")
	META_FIELD_END
META_CLASS_END

void ModelComponent::Initialize()
{
	const auto* transform = GetOwner().GetComponent<TransformComponent>();
	auto* renderService = GetOwner().GetWorld().GetService<RenderService>();
	OMEGAASSERT(transform != nullptr, "[ModelComponent] -- The object needs a TransformComponent.");
	OMEGAASSERT(renderService != nullptr, "[ModelComponent] -- The world needs a RenderService.");
	if (transform == nullptr || renderService == nullptr) return;

	mRenderService = renderService;
	mModel = &mRenderService->LoadModel(fileName);
	mBindPose.resize(mModel->skeleton.bones.size());
	Graphics::UpdateBindPose(mModel->skeleton.root, mBindPose, true);
	mRenderService->Register(*this);
}

void ModelComponent::Terminate()
{
	if (mRenderService == nullptr) return;

	mRenderService->Unregister(*this);
	mRenderService = nullptr;
	mModel = nullptr;
}

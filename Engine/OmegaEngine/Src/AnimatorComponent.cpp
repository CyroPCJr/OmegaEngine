#include "Precompiled.h"
#include "AnimatorComponent.h"

#include "GameObject.h"
#include "GameWorld.h"
#include "ModelComponent.h"
#include "RenderService.h"

using namespace Omega;

META_DERIVED_BEGIN(AnimatorComponent, Component)
	META_FIELD_BEGIN
		META_FIELD(clip, "Clip")
		META_FIELD(speed, "Speed")
	META_FIELD_END
META_CLASS_END

void AnimatorComponent::Initialize()
{
	const auto* modelComponent = GetOwner().GetComponent<ModelComponent>();
	auto* renderService = GetOwner().GetWorld().GetService<RenderService>();
	OMEGAASSERT(modelComponent != nullptr, "[AnimatorComponent] -- The object needs a ModelComponent.");
	if (modelComponent == nullptr || renderService == nullptr) return;

	// From the service, because the ModelComponent can be initialized after this one
	mModel = &renderService->LoadModel(modelComponent->fileName);
	mAnimator.Initialize(*mModel);
	Play(clip);
}

void AnimatorComponent::Terminate()
{
	mAnimator.Terminate();
	mModel = nullptr;
	mPlaying = false;
}

void AnimatorComponent::Update(float deltaTime)
{
	if (mPlaying)
	{
		mAnimator.Update(deltaTime * speed);
	}
}

bool AnimatorComponent::Play(int index, float blendTime)
{
	if (mModel == nullptr || index < 0 || index >= static_cast<int>(mModel->animationSet.clips.size())) return false;

	if (mPlaying && blendTime > 0.0f)
	{
		mAnimator.PlayAnimation(static_cast<size_t>(index), blendTime);
		return true;
	}

	mAnimator.PlayAnimation(static_cast<size_t>(index));
	mAnimator.SetTime(0.0f);
	mAnimator.Update(0.0f); // so that there is a pose before the next update
	mPlaying = true;
	return true;
}

std::span<const Math::Matrix4> AnimatorComponent::GetPose() const noexcept
{
	if (!mPlaying) return {};
	return mAnimator.GetBoneMatrices();
}

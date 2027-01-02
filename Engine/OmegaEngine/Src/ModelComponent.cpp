#include "Precompiled.h"
#include "ModelComponent.h"

#include "AnimatorComponent.h"
#include "GameObject.h"
#include "GameWorld.h"
#include "RenderService.h"
#include "TransformComponent.h"

using namespace Omega;

META_DERIVED_BEGIN(ModelComponent, Component)
	META_FIELD_BEGIN
		META_FIELD(fileName, "FileName")
		META_FIELD(castShadow, "CastShadow")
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
	mTransform = transform;
	mAnimator = GetOwner().GetComponent<AnimatorComponent>();
	mModel = &mRenderService->LoadModel(fileName);
	mBindPose.resize(mModel->skeleton.bones.size());
	Graphics::UpdateBindPose(mModel->skeleton.root, mBindPose, true);
	mBindPoseBox = mModel->bounds.GetBox(mBindPose);
	if (!mBindPose.empty())
	{
		// The shader reads a structured buffer, which a ConstantBuffer only is above the size of the uniforms
		const auto size = static_cast<uint32_t>(std::span(mBindPose).size_bytes());
		mBoneBuffer.Initialize(std::max(size, Graphics::ConstantBuffer::MAX_UNIFORM_SIZE + static_cast<uint32_t>(sizeof(Math::Matrix4))));
		mBoneBuffer.Update(mBindPose.data(), size);
	}
	mRenderService->Register(*this);
}

void ModelComponent::Terminate()
{
	if (mRenderService == nullptr) return;

	mRenderService->Unregister(*this);
	mBoneBuffer.Terminate();
	mRenderService = nullptr;
	mTransform = nullptr;
	mAnimator = nullptr;
	mModel = nullptr;
}

std::optional<Math::AABB> ModelComponent::GetBox() const
{
	const auto pose = mAnimator != nullptr ? mAnimator->GetPose() : std::span<const Math::Matrix4>();
	return pose.empty() ? mBindPoseBox : mModel->bounds.GetBox(pose);
}

void ModelComponent::UpdateBones() const
{
	if (mAnimator == nullptr || mBindPose.empty()) return;

	const auto pose = mAnimator->GetPose();
	if (!pose.empty())
	{
		mBoneBuffer.Update(pose.data(), static_cast<uint32_t>(pose.size_bytes()));
	}
}

void ModelComponent::BindBones() const
{
	if (!mBindPose.empty())
	{
		mBoneBuffer.BindVS(5);
	}
}

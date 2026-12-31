#include "Precompiled.h"
#include "Animator.h"

#include "Model.h"

using namespace Omega;
using namespace Omega::Graphics;

void Animator::Initialize(const Model& model)
{
	mModel = std::move(&model);
	mBoneMatrices.clear();
	mBoneMatrices.resize(mModel->skeleton.bones.size());
	ComputeBindPose();
}

void Animator::Terminate()
{
	mBoneMatrices.clear();
	mModel = nullptr;
}

void Animator::ComputeBindPose()
{
	UpdateBindPose(mModel->skeleton.root, mBoneMatrices, false);
}

void Animator::PlayAnimation(size_t index)
{
	OMEGAASSERT(index < mModel->animationSet.clips.size(), "[Animator] Invalid index.");
	mClipIndex = index;
	mBlendTime = 0.0f;
}

void Animator::PlayAnimation(size_t index, float blendTime)
{
	const auto& clips = mModel->animationSet.clips;
	OMEGAASSERT(index < clips.size(), "[Animator] Invalid index.");
	if (index == mClipIndex || index >= clips.size()) return;

	if (IsBlending())
	{
		ComputeBlendedPose(mPose);
		mPreviousPose.swap(mPose);
		mPreviousFrozen = true;
	}
	else
	{
		mPreviousClipIndex = mClipIndex;
		mPreviousTimer = mTimer;
		mPreviousFrozen = false;
	}
	mClipIndex = index;
	mTimer = 0.0f;
	mBlendTime = std::max(blendTime, 0.0f);
	mBlendElapsed = 0.0f;
}

void Animator::StopAnimation(bool stop)
{
	mStopped = stop;
}

void Animator::SetTime(float time)
{
	mTimer = time;
}

float Animator::WrapTime(float time, float duration)
{
	if (duration <= 0.0f) return 0.0f;
	if (time >= 0.0f && time <= duration) return time;
	const float wrapped = std::fmod(time, duration);
	return wrapped < 0.0f ? wrapped + duration : wrapped;
}

void Animator::ComputeBlendedPose(Pose& pose)
{
	const auto& clips = mModel->animationSet.clips;
	if (!mPreviousFrozen)
	{
		SamplePose(mModel->skeleton, *clips[mPreviousClipIndex], mPreviousTimer, mPreviousPose);
	}
	SamplePose(mModel->skeleton, *clips[mClipIndex], mTimer, pose);

	// Starts and ends slowly
	const float t = std::min(mBlendElapsed / mBlendTime, 1.0f);
	BlendPoses(mPreviousPose, pose, t * t * (3.0f - 2.0f * t), pose);
}

void Animator::Update(float deltaTime)
{
	const auto& clips = mModel->animationSet.clips;
	if (mClipIndex >= clips.size()) return; // the model could not be loaded
	const AnimationClip& animationClip = *clips[mClipIndex];
	mMaxDuration = animationClip.duration;

	if (!mStopped)
	{
		mTimer += deltaTime * animationClip.tickPerSecond;
		if (IsBlending())
		{
			const AnimationClip& previousClip = *clips[mPreviousClipIndex];
			mPreviousTimer = WrapTime(mPreviousTimer + deltaTime * previousClip.tickPerSecond, previousClip.duration);
			mBlendElapsed += std::abs(deltaTime); // an animation can play backwards
			if (mBlendElapsed >= mBlendTime)
			{
				mBlendTime = 0.0f;
			}
		}
	}
	mTimer = WrapTime(mTimer, mMaxDuration);

	if (IsBlending())
	{
		ComputeBlendedPose(mPose);
		UpdatePose(mModel->skeleton, mPose, mBoneMatrices, !mShowSkeleton);
	}
	else
	{
		UpdateAnimationPose(mModel->skeleton.root, mBoneMatrices, mTimer, !mShowSkeleton, animationClip);
	}

	/*const size_t size = mBoneMatrices.size();
	for (size_t i = 0; i < size; ++i)
	{
		mBoneMatricesFinal[i] = Transpose(mModel->skeleton.bones[i]->offsetTransform * mBoneMatrices[i]);
	}*/
}
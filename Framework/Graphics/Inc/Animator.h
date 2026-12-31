#pragma once

#include "Pose.h"

namespace Omega::Graphics
{
	class Model;

	class Animator
	{
	public:
		void Initialize(const Model& model);
		void Terminate();

		void ComputeBindPose();
		// Changes the animation at once, and keeps the time
		void PlayAnimation(size_t index);
		// Starts the animation from its beginning and takes blendTime, in seconds, to go from the current pose to it.
		// The previous animation keeps moving meanwhile. If the animation is already the current one, nothing changes,
		// so it can be called every frame.
		void PlayAnimation(size_t index, float blendTime);
		bool IsBlending() const { return mBlendTime > 0.0f; }

		// Holds the pose until it is called with false. SetTime still works.
		void StopAnimation(bool stop);
		void SetTime(float time);

		void Update(float deltaTime);

		inline auto& GetBoneMatrices() const { return mBoneMatrices; }
		inline auto& GetBoneMatricesFinalTransform() const { return mBoneMatricesFinal; }

		inline float GetMaxDuration() const { return mMaxDuration; }

		inline void ShowSkeleton(bool show) { mShowSkeleton = show; }
	private:
		static float WrapTime(float time, float duration);
		void ComputeBlendedPose(Pose& pose);

		const Model* mModel = nullptr;
		float mMaxDuration = 0.0f;
		float mTimer = 0.0f;
		size_t mClipIndex = 0;
		bool mShowSkeleton = false;
		bool mStopped = false;

		// While an animation replaces another one
		float mBlendTime = 0.0f; // zero when there is no blend
		float mBlendElapsed = 0.0f;
		size_t mPreviousClipIndex = 0;
		float mPreviousTimer = 0.0f;
		bool mPreviousFrozen = false; // the blend started in the middle of another one, so it leaves from a fixed pose
		Pose mPreviousPose;
		Pose mPose;

		std::vector<Omega::Math::Matrix4> mBoneMatrices;
		Omega::Math::Matrix4 mBoneMatricesFinal[128];
	};

}
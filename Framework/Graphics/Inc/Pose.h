#pragma once

#include "Skeleton.h"

namespace Omega::Graphics
{
	// Where a bone is in relation to its parent, in parts that can be blended
	struct BoneTransform
	{
		Math::Vector3 position = Math::Vector3::Zero;
		Math::Quaternion rotation = Math::Quaternion::Identity;
		Math::Vector3 scale = Math::Vector3::One;
	};

	// One transform per bone, in the order of their indices
	using Pose = std::vector<BoneTransform>;

	// Without the shear, which these parts cannot hold
	BoneTransform Decompose(const Math::Matrix4& transform);

	// The pose of the clip at that time, in ticks. The bones that the clip does not move stay in the bind pose.
	void SamplePose(const Skeleton& skeleton, const AnimationClip& clip, float time, Pose& pose);

	// Zero gives the first pose and one gives the second. The result can be one of them.
	void BlendPoses(const Pose& from, const Pose& to, float weight, Pose& result);

	// The same matrices as UpdateAnimationPose, for a pose that is already known
	void UpdatePose(const Skeleton& skeleton, const Pose& pose, std::vector<Math::Matrix4>& boneMatrices, bool showSkeletonOffSet);
}

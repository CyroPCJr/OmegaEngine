#include "Precompiled.h"
#include "Pose.h"

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	void UpdateBone(const Bone& bone, const Pose& pose, std::vector<Matrix4>& boneMatrices, bool showSkeletonOffSet)
	{
		const BoneTransform& local = pose[bone.index];
		Matrix4 transform = Matrix4::Transform(local.position, local.rotation, local.scale);
		boneMatrices[bone.index] = bone.parent != nullptr ? transform * boneMatrices[bone.parent->index] : transform;

		for (const Bone* child : bone.children)
		{
			UpdateBone(*child, pose, boneMatrices, showSkeletonOffSet);
		}

		if (showSkeletonOffSet)
		{
			Matrix4 offset = bone.offsetTransform;
			boneMatrices[bone.index] = Transpose(offset * boneMatrices[bone.index]);
		}
	}
}

BoneTransform Omega::Graphics::Decompose(const Matrix4& transform)
{
	const Vector3 right = GetRight(transform);
	const Vector3 up = GetUp(transform);
	const Vector3 forward = GetForward(transform);

	BoneTransform result;
	result.position = GetTranslation(transform);
	result.scale = { Magnitude(right), Magnitude(up), Magnitude(forward) };
	if (result.scale.x == 0.0f || result.scale.y == 0.0f || result.scale.z == 0.0f)
	{
		return result; // flat, so there is no rotation to find
	}
	if (Dot(Cross(right, up), forward) < 0.0f)
	{
		result.scale.x = -result.scale.x; // a mirror is not a rotation
	}

	const Vector3 x = right * (1.0f / result.scale.x);
	const Vector3 y = up * (1.0f / result.scale.y);
	const Vector3 z = forward * (1.0f / result.scale.z);
	result.rotation = Normalize(Quaternion::RotationMatrix(
	{
		x.x, x.y, x.z, 0.0f,
		y.x, y.y, y.z, 0.0f,
		z.x, z.y, z.z, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f
	}));
	return result;
}

void Omega::Graphics::SamplePose(const Skeleton& skeleton, const AnimationClip& clip, float time, Pose& pose)
{
	pose.resize(skeleton.bones.size());
	for (const auto& bone : skeleton.bones)
	{
		// As in UpdateAnimationPose, no clip moves the root
		const Animation* animation = bone->parent != nullptr ? clip.boneAnimations[bone->index].get() : nullptr;
		pose[bone->index] = animation != nullptr
			? BoneTransform{ animation->GetPositionOptimized(time), animation->GetRotationOptimized(time), animation->GetScaleOptimized(time) }
			: Decompose(bone->toParentTransform);
	}
}

void Omega::Graphics::BlendPoses(const Pose& from, const Pose& to, float weight, Pose& result)
{
	OMEGAASSERT(from.size() == to.size(), "[Pose] The poses are not of the same skeleton.");
	const size_t size = std::min(from.size(), to.size());
	result.resize(size);
	for (size_t i = 0; i < size; ++i)
	{
		result[i] =
		{
			Lerp<Vector3>(from[i].position, to[i].position, weight),
			Slerp(from[i].rotation, to[i].rotation, weight),
			Lerp<Vector3>(from[i].scale, to[i].scale, weight)
		};
	}
}

void Omega::Graphics::UpdatePose(const Skeleton& skeleton, const Pose& pose, std::vector<Matrix4>& boneMatrices, bool showSkeletonOffSet)
{
	if (skeleton.root != nullptr)
	{
		UpdateBone(*skeleton.root, pose, boneMatrices, showSkeletonOffSet);
	}
}

#include "Precompiled.h"
#include "AnimationIO.h"

#include <cstring>

using namespace Omega;
using namespace Omega::Graphics;

void AnimationIO::Write(FILE* file, const Animation& animation)
{
	fprintf(file, "PositionCount: %d\n", static_cast<int>(animation.mPositionKeys.size()));
	for (auto& position : animation.mPositionKeys)
	{
		fprintf(file, "Position/Time: %f %f %f %.2f\n", position.key.x, position.key.y, position.key.z, position.time);
	}

	fprintf(file, "RotationCount: %d\n", static_cast<int>(animation.mRotationKeys.size()));
	for (auto& rotation : animation.mRotationKeys)
	{
		fprintf(file, "Rotation/Time: %f %f %f %f %.2f\n", rotation.key.x, rotation.key.y, rotation.key.z, rotation.key.w, rotation.time);
	}

	fprintf(file, "ScaleCount: %d\n", static_cast<int>(animation.mScaleKeys.size()));
	for (auto& scaling : animation.mScaleKeys)
	{
		fprintf(file, "Scale/Time: %f %f %f %.2f\n", scaling.key.x, scaling.key.y, scaling.key.z, scaling.time);
	}

}

bool AnimationIO::Read(FILE* file, Animation& animation)
{
	uint32_t count = 0;
	if (fscanf(file, "PositionCount: %u\n", &count) != 1) return false;
	animation.mPositionKeys.clear();
	for (uint32_t i = 0; i < count; ++i)
	{
		auto& position = animation.mPositionKeys.emplace_back();
		if (fscanf(file, "Position/Time: %f %f %f %f\n", &position.key.x, &position.key.y, &position.key.z, &position.time) != 4) return false;
	}

	if (fscanf(file, "RotationCount: %u\n", &count) != 1) return false;
	animation.mRotationKeys.clear();
	for (uint32_t i = 0; i < count; ++i)
	{
		auto& rotation = animation.mRotationKeys.emplace_back();
		// Files from before w was saved have one value less
		if (fscanf(file, "Rotation/Time: %f %f %f %f %f\n", &rotation.key.x, &rotation.key.y, &rotation.key.z, &rotation.key.w, &rotation.time) != 5) return false;
	}

	if (fscanf(file, "ScaleCount: %u\n", &count) != 1) return false;
	animation.mScaleKeys.clear();
	for (uint32_t i = 0; i < count; ++i)
	{
		auto& scaling = animation.mScaleKeys.emplace_back();
		if (fscanf(file, "Scale/Time: %f %f %f %f\n", &scaling.key.x, &scaling.key.y, &scaling.key.z, &scaling.time) != 4) return false;
	}
	return true;
}

void AnimationIO::Write(FILE* file, const AnimationClip& animationClip)
{
	for (auto& clips : animationClip.boneAnimations)
	{
		if (clips)
		{
			fprintf(file, "[AnimationPos]\n");
			Write(file, *clips);
		}
		else
		{
			fprintf(file, "[Empty]\n");
		}
	}

}

bool AnimationIO::Read(FILE* file, AnimationClip& animationClip)
{
	uint32_t boneAnimationCount = 0;
	if (fscanf(file, "BoneAnimationCount: %u\n", &boneAnimationCount) != 1) return false;
	animationClip.boneAnimations.clear();
	for (uint32_t i = 0; i < boneAnimationCount; ++i)
	{
		char tag[20]{};
		if (fscanf(file, "%19s\n", tag) != 1) return false;

		auto& boneAnimation = animationClip.boneAnimations.emplace_back();
		if (strcmp(tag, "[AnimationPos]") == 0)
		{
			boneAnimation = std::make_unique<Animation>();
			if (!Read(file, *boneAnimation)) return false;
		}
		else if (strcmp(tag, "[Empty]") != 0)
		{
			return false;
		}
	}
	return true;
}

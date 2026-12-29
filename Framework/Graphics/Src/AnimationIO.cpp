#include "Precompiled.h"
#include "AnimationIO.h"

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

void AnimationIO::Read(FILE* file, Animation& animation)
{
	uint32_t count = 0;
	fscanf(file, "PositionCount: %d\n", &count);
	if (count > 0)
	{
		animation.mPositionKeys.resize(count);
		for (auto& position : animation.mPositionKeys)
		{
			fscanf(file, "Position/Time: %f %f %f %f\n", &position.key.x, &position.key.y, &position.key.z, &position.time);
		}
	}

	count = 0;
	fscanf(file, "RotationCount: %d\n", &count);
	if (count > 0)
	{
		animation.mRotationKeys.resize(count);
		for (auto& rotation : animation.mRotationKeys)
		{
			[[maybe_unused]] const int valuesRead = fscanf(file, "Rotation/Time: %f %f %f %f %f\n", &rotation.key.x, &rotation.key.y, &rotation.key.z, &rotation.key.w, &rotation.time);
			// Files from before w was saved have one value less
			OMEGAASSERT(valuesRead == 5, "AnimationIO -- Incomplete rotation. Convert the model again with ModelImporter.");
		}
	}

	count = 0;
	fscanf(file, "ScaleCount: %d\n", &count);
	if (count > 0)
	{
		animation.mScaleKeys.resize(count);
		for (auto& scaling : animation.mScaleKeys)
		{
			fscanf(file, "Scale/Time: %f %f %f %f\n", &scaling.key.x, &scaling.key.y, &scaling.key.z, &scaling.time);
		}
	}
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

void AnimationIO::Read(FILE* file, AnimationClip& animationClip)
{
	uint32_t boneAnimationCout = 0;
	fscanf(file, "BoneAnimationCount: %d\n", &boneAnimationCout);
	animationClip.boneAnimations.resize(boneAnimationCout);
	char empty[20];
	for (uint32_t i = 0; i < boneAnimationCout; ++i)
	{
		//std::string emptyblock = empty;
		fscanf(file, "%19s\n", empty);
		if (std::string(empty) != "[Empty]")
		{
			auto boneAnimation = std::make_unique<Animation>();
			animationClip.boneAnimations[i] = std::move(boneAnimation);
			Read(file, *animationClip.boneAnimations[i]);
		}
	}
}
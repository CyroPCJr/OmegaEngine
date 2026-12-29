#pragma once

#include "ModelData.h"

namespace Omega::Graphics
{
	class ModelLoader
	{
	public:
		static void LoadModel(const std::filesystem::path& fileName, ModelData& model);
		static void LoadSkeleton(const std::filesystem::path& fileName, Skeleton& skeleton);
		static void LoadAnimationSet(const std::filesystem::path& fileName, AnimationSet& animationSet);
	};
}

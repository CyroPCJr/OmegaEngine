#pragma once

#include "ModelData.h"

namespace Omega::Graphics
{
	// Reads the files that ModelImporter writes. When a file is missing, incomplete or invalid,
	// each function logs the reason, leaves its result empty and returns false.
	class ModelLoader
	{
	public:
		[[nodiscard]] static bool LoadModel(const std::filesystem::path& fileName, ModelData& model);
		[[nodiscard]] static bool LoadSkeleton(const std::filesystem::path& fileName, Skeleton& skeleton);
		[[nodiscard]] static bool LoadAnimationSet(const std::filesystem::path& fileName, AnimationSet& animationSet);
	};
}

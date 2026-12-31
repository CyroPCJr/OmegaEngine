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

		// Adds the animations of another model after the ones that this model already has. The bones are matched by their
		// names, so both need the same kind of skeleton. The ones that this model does not have are ignored.
		// Returns false, and adds nothing, if the files are not valid or no animated bone is in this model.
		[[nodiscard]] static bool AddAnimations(const std::filesystem::path& fileName, ModelData& model);
	};
}

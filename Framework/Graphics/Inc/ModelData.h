#pragma once

#include "AnimationSet.h"
#include "Material.h"
#include "Mesh.h"
#include "Skeleton.h"

namespace Omega::Graphics
{
	// CPU side of a model. It does not depend on any graphics API, so tools can use it too.
	struct ModelData
	{
		struct MeshData
		{
			SkinnedMesh mesh;
			uint32_t materialIndex = 0;
		};

		struct MaterialData
		{
			Material material;
			std::string diffuseMapName;
		};

		std::vector<MeshData> meshData;
		std::vector<MaterialData> materialData;
		Skeleton skeleton;
		AnimationSet animationSet;
	};
}

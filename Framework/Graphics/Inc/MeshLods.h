#pragma once

#include "Mesh.h"

namespace Omega::Graphics
{
	// Versions of a mesh with fewer and fewer triangles, to draw it when it is small on the screen. All of them use the
	// same vertices, so each one is only a part of one list of indices.
	class MeshLods
	{
	public:
		struct Lod
		{
			uint32_t firstIndex = 0;
			uint32_t indexCount = 0;
			float error = 0.0f; // how far its surface is from the one of the mesh, in the space of the mesh
		};

		// The first version has all the triangles. Small meshes, and the ones that cannot lose triangles, have only that one.
		void Initialize(const SkinnedMesh& mesh);

		// The version with the fewest triangles among the ones that are not wrong by more than the error
		const Lod& Select(float maxError) const noexcept { return Select(mLods, maxError); }
		// The same for a depth map. It can have even fewer triangles, because only the shape matters.
		const Lod& SelectDepth(float maxError) const noexcept { return Select(mDepthLods, maxError); }

		std::span<const Lod> GetLods() const noexcept { return mLods; }
		std::span<const Lod> GetDepthLods() const noexcept { return mDepthLods; }
		const std::vector<uint32_t>& GetIndices() const noexcept { return mIndices; }

	private:
		static const Lod& Select(const std::vector<Lod>& lods, float maxError) noexcept;

		std::vector<Lod> mLods{ 1 };
		std::vector<Lod> mDepthLods{ 1 };
		std::vector<uint32_t> mIndices;
	};
}

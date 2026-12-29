#pragma once

#include "MeshBuffer.h"

#include <bit>

namespace Omega::Graphics
{
	// Vertices that change in every frame. The buffer grows when it is needed, because SDL keeps
	// a copy of the whole buffer for each frame that the GPU has not finished.
	template<class VertexType>
	class FrameVertices
	{
	public:
		void Terminate() { mMesh.Terminate(); }

		// Returns the mesh with these vertices
		MeshBuffer& Update(std::span<const VertexType> vertices)
		{
			const uint32_t count = static_cast<uint32_t>(vertices.size());
			if (count > mMesh.GetMaxVertexCount())
			{
				constexpr uint32_t minimum = 1024u;
				mMesh.Terminate();
				mMesh.Initialize<VertexType>(nullptr, std::bit_ceil(std::max(count, minimum)), true);
			}
			mMesh.Update(vertices.data(), count);
			return mMesh;
		}

	private:
		MeshBuffer mMesh;
	};
}

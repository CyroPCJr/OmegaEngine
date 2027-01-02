#pragma once

#include "Mesh.h"

struct SDL_GPUBuffer;
struct SDL_GPUTransferBuffer;

namespace Omega::Graphics
{
	class MeshBuffer
	{
	public:
		enum class Topology
		{
			Lines,
			Triangles
		};

		template<class MeshType>
			requires requires(const MeshType& mesh) { mesh.vertices; }
		void Initialize(const MeshType& mesh, bool dynamic = false)
		{
			Initialize(mesh.vertices.data(),
				static_cast<unsigned int>(mesh.vertices.size()),
				mesh.indices.data(),
				static_cast<unsigned int>(mesh.indices.size()),
				dynamic
			);
		}

		template<class VertexType>
		void Initialize(const VertexType* vertices, unsigned int vertexCount, bool dynamic = false)
		{
			Initialize(vertices, sizeof(VertexType), vertexCount, nullptr, 0, dynamic);
		}
		
		template<class VertexType>
		void Initialize(const VertexType* vertices, unsigned int vertexCount, const uint32_t* indices, unsigned int indexCount, bool dynamic = false)
		{
			Initialize(vertices, sizeof(VertexType), vertexCount, indices, indexCount, dynamic);
		}

		void SetTopology(Topology topology);
		void Update(const void* vertexData, uint32_t numVertices);
		void Terminate();
		void Draw() const;
		// Only some of the vertices, without the indices
		void Draw(uint32_t firstVertex, uint32_t vertexCount) const;
		// Only some of the indices
		void DrawIndices(uint32_t firstIndex, uint32_t indexCount) const;

		uint32_t GetMaxVertexCount() const noexcept { return mVertexBuffer != nullptr ? mMaxVertexCount : 0u; }

	private:
		void Initialize(const void* vertices, unsigned int vertexSize, unsigned int vertexCount, const uint32_t* indices, unsigned int indexCount, bool dynamic);

		SDL_GPUBuffer* mVertexBuffer = nullptr;
		SDL_GPUBuffer* mIndexBuffer = nullptr;
		SDL_GPUTransferBuffer* mTransferBuffer = nullptr; // only in dynamic buffers
		Topology mTopology = Topology::Triangles;
		unsigned int mVertexSize = 0;
		unsigned int mIndiceCount = 0;
		unsigned int mVertexCount = 0;
		unsigned int mMaxVertexCount = 0;
	};
}
#include "Precompiled.h"
#include "MeshLods.h"

#include <meshoptimizer.h>

using namespace Omega::Graphics;

namespace
{
	constexpr size_t MAX_LODS = 6;
	constexpr size_t MIN_INDICES = 3 * 64; // below this, a draw costs more than its triangles
	constexpr float MAX_ERROR = 0.1f; // part of the size of the mesh

	// What a vertex needs besides its position, or nothing
	struct Attributes
	{
		std::span<const float> values;
		std::span<const float> weights;
	};

	// The vertex shader runs again for a vertex that is not among the last ones, so the order of the triangles matters
	void AddLod(std::vector<MeshLods::Lod>& lods, std::vector<uint32_t>& allIndices, std::span<const uint32_t> indices, size_t vertexCount, float error)
	{
		const size_t first = allIndices.size();
		allIndices.resize(first + indices.size());
		meshopt_optimizeVertexCache(allIndices.data() + first, indices.data(), indices.size(), vertexCount);
		lods.push_back({ static_cast<uint32_t>(first), static_cast<uint32_t>(indices.size()), error });
	}

	void AddLods(std::vector<MeshLods::Lod>& lods, std::vector<uint32_t>& allIndices, const std::vector<BoneVertex>& vertices,
		const std::vector<uint32_t>& indices, const Attributes& attributes)
	{
		AddLod(lods, allIndices, indices, vertices.size(), 0.0f);

		const float* positions = &vertices.front().position.x;
		const float scale = meshopt_simplifyScale(positions, vertices.size(), sizeof(BoneVertex));
		std::vector<uint32_t> lodIndices(indices.size());
		size_t lastCount = indices.size();
		while (lods.size() < MAX_LODS && lastCount / 2 >= MIN_INDICES)
		{
			// Always from the original, so that the error is also from it
			float error = 0.0f;
			const size_t count = meshopt_simplifyWithAttributes(lodIndices.data(), indices.data(), indices.size(),
				positions, vertices.size(), sizeof(BoneVertex),
				attributes.values.data(), attributes.weights.size_bytes(), attributes.weights.data(), attributes.weights.size(),
				nullptr, lastCount / 6 * 3, MAX_ERROR, 0, &error);
			if (count == 0 || count > lastCount / 4 * 3) break; // not worth another version

			AddLod(lods, allIndices, std::span(lodIndices).first(count), vertices.size(), std::max(error * scale, lods.back().error));
			lastCount = count;
		}
	}
}

void MeshLods::Initialize(const SkinnedMesh& mesh)
{
	mLods.clear();
	mDepthLods.clear();
	mIndices.clear();

	const auto& vertices = mesh.vertices;
	const bool isValid = mesh.indices.size() % 3 == 0 && std::ranges::all_of(mesh.indices, [&vertices](uint32_t index) { return index < vertices.size(); });
	OMEGAASSERT(isValid, "[MeshLods] The indices do not match the vertices.");
	if (!isValid || mesh.indices.empty())
	{
		mLods.emplace_back();
		mDepthLods.emplace_back();
		return;
	}

	constexpr float weights[] = { 0.5f, 0.5f, 0.5f, 1.0f, 1.0f }; // of the normal and of the texture coordinates
	std::vector<float> values;
	values.reserve(vertices.size() * std::size(weights));
	for (const BoneVertex& vertex : vertices)
	{
		values.insert(values.end(), { vertex.normal.x, vertex.normal.y, vertex.normal.z, vertex.texcoord.x, vertex.texcoord.y });
	}
	AddLods(mLods, mIndices, vertices, mesh.indices, { values, weights });

	// Without the normals and the texture coordinates, many vertices are equal, and the shader runs only once for them
	const meshopt_Stream streams[] =
	{
		{ &vertices.front().position, sizeof(BoneVertex::position), sizeof(BoneVertex) },
		{ &vertices.front().boneIndices, sizeof(BoneVertex::boneIndices), sizeof(BoneVertex) },
		{ &vertices.front().boneWeights, sizeof(BoneVertex::boneWeights), sizeof(BoneVertex) }
	};
	std::vector<uint32_t> depthIndices(mesh.indices.size());
	meshopt_generateShadowIndexBufferMulti(depthIndices.data(), mesh.indices.data(), mesh.indices.size(), vertices.size(), streams, std::size(streams));
	AddLods(mDepthLods, mIndices, vertices, depthIndices, {});
}

const MeshLods::Lod& MeshLods::Select(const std::vector<Lod>& lods, float maxError) noexcept
{
	size_t index = 0;
	while (index + 1 < lods.size() && lods[index + 1].error <= maxError)
	{
		++index;
	}
	return lods[index];
}

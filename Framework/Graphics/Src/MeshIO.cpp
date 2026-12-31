#include "Precompiled.h"
#include "MeshIO.h"

using namespace Omega::Graphics;

namespace
{
	// The number of items, and then their bytes
	template<class T>
	void WriteBinary(FILE* file, const std::vector<T>& items)
	{
		const auto count = static_cast<uint32_t>(items.size());
		fwrite(&count, sizeof(count), 1, file);
		fwrite(items.data(), sizeof(T), items.size(), file);
	}

	template<class T>
	bool ReadBinary(FILE* file, std::vector<T>& items)
	{
		uint32_t count = 0;
		if (fread(&count, sizeof(count), 1, file) != 1) return false;
		items.clear();
		// One by one, so a wrong count cannot ask for all the memory
		for (uint32_t i = 0; i < count; ++i)
		{
			T item;
			if (fread(&item, sizeof(T), 1, file) != 1) return false;
			items.push_back(item);
		}
		return true;
	}
}

void MeshIO::Write(FILE* file, const SkinnedMesh& mesh, bool binary)
{
	if (binary)
	{
		WriteBinary(file, mesh.vertices);
		WriteBinary(file, mesh.indices);
	}
	else
	{
		fprintf(file, "VerticesCount: %d\n", static_cast<uint32_t>(mesh.vertices.size()));
		for (auto& vertex : mesh.vertices)
		{
			fprintf(file, "%f %f %f %f %f %f %f %f %f %f %f %d %d %d %d %f %f %f %f\n",
				vertex.position.x, vertex.position.y, vertex.position.z,
				vertex.normal.x, vertex.normal.y, vertex.normal.z,
				vertex.tangent.x, vertex.tangent.y, vertex.tangent.z,
				vertex.texcoord.x, vertex.texcoord.y,
				vertex.boneIndices[0], vertex.boneIndices[1], vertex.boneIndices[2], vertex.boneIndices[3],
				vertex.boneWeights[0], vertex.boneWeights[1], vertex.boneWeights[2], vertex.boneWeights[3]);
		}

		uint32_t indicesSize = static_cast<uint32_t>(mesh.indices.size());
		fprintf(file, "IndexCount: %d\n", indicesSize);
		for (uint32_t i = 0; i < indicesSize; i += 3)
		{
			fprintf(file, "%i %i %i\n",
				mesh.indices[i + 0],
				mesh.indices[i + 1],
				mesh.indices[i + 2]);
		}

	}

}

bool MeshIO::Read(FILE* file, SkinnedMesh& mesh, bool binary)
{
	if (binary)
	{
		return ReadBinary(file, mesh.vertices) && ReadBinary(file, mesh.indices)
			&& mesh.indices.size() % 3 == 0
			&& std::ranges::all_of(mesh.indices, [&](uint32_t index) { return index < mesh.vertices.size(); });
	}

	// The vectors grow while there is data, so a wrong count cannot ask for all the memory
	uint32_t numVertices = 0;
	if (fscanf(file, "VerticesCount: %u\n", &numVertices) != 1) return false;
	mesh.vertices.clear();
	for (uint32_t i = 0; i < numVertices; ++i)
	{
		BoneVertex v;
		if (fscanf(file, "%f %f %f %f %f %f %f %f %f %f %f %d %d %d %d %f %f %f %f\n",
			&v.position.x, &v.position.y, &v.position.z,
			&v.normal.x, &v.normal.y, &v.normal.z,
			&v.tangent.x, &v.tangent.y, &v.tangent.z,
			&v.texcoord.x, &v.texcoord.y,
			&v.boneIndices[0], &v.boneIndices[1], &v.boneIndices[2], &v.boneIndices[3],
			&v.boneWeights[0], &v.boneWeights[1], &v.boneWeights[2], &v.boneWeights[3]) != 19)
		{
			return false;
		}
		mesh.vertices.push_back(v);
	}

	uint32_t numIndices = 0;
	if (fscanf(file, "IndexCount: %u\n", &numIndices) != 1 || numIndices % 3 != 0) return false;
	mesh.indices.clear();
	for (uint32_t i = 0; i < numIndices; i += 3)
	{
		std::array<uint32_t, 3> triangle{};
		if (fscanf(file, "%u %u %u\n", &triangle[0], &triangle[1], &triangle[2]) != 3)
		{
			return false;
		}

		for (const uint32_t index : triangle)
		{
			if (index >= numVertices) return false;
			mesh.indices.push_back(index);
		}
	}
	return true;
}

void MeshIO::Write(FILE* file, const Material& material)
{
	fprintf(file, "Ambient: %f %f %f %f\n",
		material.ambient.x, material.ambient.y, material.ambient.z, material.ambient.w);
	fprintf(file, "Diffuse: %f %f %f %f\n",
		material.diffuse.x, material.diffuse.y, material.diffuse.z, material.diffuse.w);
	fprintf(file, "Specular: %f %f %f %f\n",
		material.specular.x, material.specular.y, material.specular.z, material.specular.w);
	fprintf(file, "Power: %f\n", material.power);
}

bool MeshIO::Read(FILE* file, Material& material)
{
	return fscanf(file, "Ambient: %f %f %f %f\n",
			&material.ambient.x, &material.ambient.y, &material.ambient.z, &material.ambient.w) == 4
		&& fscanf(file, "Diffuse: %f %f %f %f\n",
			&material.diffuse.x, &material.diffuse.y, &material.diffuse.z, &material.diffuse.w) == 4
		&& fscanf(file, "Specular: %f %f %f %f\n",
			&material.specular.x, &material.specular.y, &material.specular.z, &material.specular.w) == 4
		&& fscanf(file, "Power: %f\n", &material.power) == 1;
}

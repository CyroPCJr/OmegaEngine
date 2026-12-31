#include "Precompiled.h"
#include "ObjLoader.h"

using namespace Omega;
using namespace Omega::Graphics;

bool ObjLoader::Load(const std::filesystem::path& filePath, float scale, Mesh& mesh)
{
	std::vector<uint32_t> positionIndices, normalIndices, uvIndices;
	std::vector<Math::Vector3> positions;
	std::vector<Math::Vector3> normals;
	std::vector<Math::Vector2> uvs;

	FILE* file = Core::FileOpen(filePath, "r");
	mesh = {};
	if (file == nullptr)
	{
		Core::DebugLog("[ObjLoader] Failed to open %s\n", filePath.string().c_str());
		return false;
	}

	bool isValid = true;
	while (isValid)
	{
		char buffer[128]{};
		if (fscanf(file, "%127s", buffer) == EOF)
		{
			break;
		}

		if (strcmp(buffer, "v") == 0)
		{
			Math::Vector3 position;
			isValid = fscanf(file, "%f %f %f\n", &position.x, &position.y, &position.z) == 3;
			positions.push_back(position * scale);
		}
		else if (strcmp(buffer, "vt") == 0)
		{
			Math::Vector2 uv;
			isValid = fscanf(file, "%f %f\n", &uv.x, &uv.y) == 2;
			uvs.push_back({uv.x, 1.0f - uv.y});
		}
		else if (strcmp(buffer, "vn") == 0)
		{
			Math::Vector3 normal;
			isValid = fscanf(file, "%f %f %f\n", &normal.x, &normal.y, &normal.z) == 3;
			normals.push_back(normal);
		}
		else if (strcmp(buffer, "f") == 0)
		{
			uint32_t v[4]{}, t[4]{}, n[4]{};
			if (fgets(buffer, sizeof(buffer), file) == nullptr)
			{
				isValid = false;
			}
			else
			{
				if (sscanf(buffer, "%u/%u/%u %u/%u/%u %u/%u/%u %u/%u/%u\n",
					&v[0], &t[0], &n[0],
					&v[1], &t[1], &n[1],
					&v[2], &t[2], &n[2],
					&v[3], &t[3], &n[3]) == 12)
				{
					positionIndices.push_back(v[0]);
					positionIndices.push_back(v[1]);
					positionIndices.push_back(v[2]);

					uvIndices.push_back(t[0]);
					uvIndices.push_back(t[1]);
					uvIndices.push_back(t[2]);

					normalIndices.push_back(n[0]);
					normalIndices.push_back(n[1]);
					normalIndices.push_back(n[2]);

					positionIndices.push_back(v[0]);
					positionIndices.push_back(v[2]);
					positionIndices.push_back(v[3]);

					uvIndices.push_back(t[0]);
					uvIndices.push_back(t[2]);
					uvIndices.push_back(t[3]);

					normalIndices.push_back(n[0]);
					normalIndices.push_back(n[2]);
					normalIndices.push_back(n[3]);
				}
				else if (sscanf(buffer, "%u/%u/%u %u/%u/%u %u/%u/%u\n",
					&v[0], &t[0], &n[0],
					&v[1], &t[1], &n[1],
					&v[2], &t[2], &n[2]) == 9)
				{
					positionIndices.push_back(v[0]);
					positionIndices.push_back(v[1]);
					positionIndices.push_back(v[2]);

					uvIndices.push_back(t[0]);
					uvIndices.push_back(t[1]);
					uvIndices.push_back(t[2]);

					normalIndices.push_back(n[0]);
					normalIndices.push_back(n[1]);
					normalIndices.push_back(n[2]);
				}
				else
				{
					isValid = false;
				}
			}
		}
		else
		{
			// Comments and the lines that the loader does not use
			[[maybe_unused]] const int skipped = fscanf(file, "%*[^\n]");
		}
	}
	fclose(file);

	// The indices start at 1
	const auto areInside = [](const std::vector<uint32_t>& indices, size_t count)
	{
		return std::ranges::all_of(indices, [count](uint32_t index) { return index >= 1 && index <= count; });
	};
	if (!isValid
		|| !areInside(positionIndices, positions.size())
		|| !areInside(normalIndices, normals.size())
		|| !areInside(uvIndices, uvs.size()))
	{
		Core::DebugLog("[ObjLoader] %s is incomplete or invalid\n", filePath.string().c_str());
		return false;
	}

	// Reconstruct vertices
	std::vector<Vertex> vertices;
	vertices.reserve(positionIndices.size());
	for (size_t i = 0, size = positionIndices.size(); i < size; ++i)
	{
		Vertex vertex;
		vertex.position = positions[positionIndices[i] - 1];
		vertex.normal = normals[normalIndices[i] - 1];
		vertex.texcoord = uvs[uvIndices[i] - 1];
		vertices.emplace_back(vertex);
	}

	std::vector<uint32_t> indices;
	indices.resize(vertices.size());
	std::iota(indices.begin(), indices.end(), 0u); // fill 0,1,2,3...

	mesh.vertices = std::move(vertices);
	mesh.indices = std::move(indices);
	return true;
}

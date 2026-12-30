#pragma once

#include "Mesh.h"

namespace Omega::Graphics
{

	class ObjLoader
	{
	public:
		// When the file is missing or invalid, logs the reason, leaves the mesh empty and returns false.
		// The format has no counts, so a file that ends between two lines cannot be detected.
		static bool Load(const std::filesystem::path& filePath, float scale, Mesh& mesh);
	private:

	};
}
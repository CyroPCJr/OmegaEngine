#pragma once
#include "Mesh.h"
#include "Material.h"

namespace Omega::Graphics::MeshIO
{
	// For binary, open the file with "wb" and "rb". ModelImporter and ModelLoader use text.
	void Write(FILE* file, const SkinnedMesh& mesh, bool binary = false);
	[[nodiscard]] bool Read(FILE* file, SkinnedMesh& mesh, bool binary = false);
	void Write(FILE* file, const Material& material);
	[[nodiscard]] bool Read(FILE* file, Material& material);
}
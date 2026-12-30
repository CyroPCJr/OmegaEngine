#pragma once

#include "ModelData.h"
#include "Texture.h"
#include "MeshBuffer.h"

namespace Omega::Graphics
{

	// Model data plus the GPU resources needed to draw it
	class Model : public ModelData
	{
	public:
		// When a file cannot be read, the reason is logged and the model stays empty, so it draws nothing
		bool Initialize(const std::filesystem::path& fileName);
		void Terminate();

		void Draw() const;
	public:
		std::vector<MeshBuffer> meshBuffers; // One per mesh
		std::vector<std::unique_ptr<Texture>> diffuseMaps; // One per material
	};

}

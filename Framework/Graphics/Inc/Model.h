#pragma once

#include "MeshLods.h"
#include "ModelBounds.h"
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

		// With an error above zero, in the space of the model, it can draw fewer triangles: see MeshLods
		void Draw(float maxError = 0.0f) const;
		// The same for a depth map, which needs neither the textures nor all of the vertices
		void DrawDepth(float maxError = 0.0f) const;

		// False when the camera cannot see any part of the model, so there is no need to draw it. The bone matrices are
		// the ones that go to the shader, and they are empty for a model without bones.
		bool IsVisible(const Math::Frustum& frustum, const Math::Matrix4& world, std::span<const Math::Matrix4> boneMatrices = {}) const;
	public:
		std::vector<MeshBuffer> meshBuffers; // One per mesh, with the indices of all of its lods
		std::vector<MeshLods> lods; // One per mesh
		std::vector<std::unique_ptr<Texture>> diffuseMaps; // One per material
		ModelBounds bounds;
	};

}

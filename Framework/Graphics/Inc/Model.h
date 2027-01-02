#pragma once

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

		void Draw() const;

		// False when the camera cannot see any part of the model, so there is no need to draw it. The bone matrices are
		// the ones that go to the shader, and they are empty for a model without bones.
		bool IsVisible(const Math::Frustum& frustum, const Math::Matrix4& world, std::span<const Math::Matrix4> boneMatrices = {}) const;
	public:
		std::vector<MeshBuffer> meshBuffers; // One per mesh
		std::vector<std::unique_ptr<Texture>> diffuseMaps; // One per material
		ModelBounds bounds;
	};

}

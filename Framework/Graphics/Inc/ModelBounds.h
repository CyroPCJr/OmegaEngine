#pragma once

#include "ModelData.h"

namespace Omega::Graphics
{
	// Knows how much space a model takes in any pose, without looking at its vertices again.
	// Each bone has a box with the vertices that it moves. A vertex is always between the places where its bones
	// put it, so it never leaves the boxes. This does not include the displacement of a bump map.
	class ModelBounds
	{
	public:
		void Initialize(const ModelData& model);

		// The box in the space of the model, or nothing if the model has no vertices. The matrices are the ones that go
		// to the shader, such as Animator::GetBoneMatrices. Without them, the box is of the model as it was saved.
		std::optional<Math::AABB> GetBox(std::span<const Math::Matrix4> boneMatrices = {}) const;

	private:
		struct BoneBox
		{
			size_t boneIndex = 0;
			Math::AABB box;
		};
		std::vector<BoneBox> mBoneBoxes;
		std::optional<Math::AABB> mFixedBox; // of the vertices that no bone moves
	};
}

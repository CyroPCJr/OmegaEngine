#include "Precompiled.h"
#include "ModelBounds.h"

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	// Grows with each point or box
	struct Range
	{
		Vector3 min{ std::numeric_limits<float>::max() };
		Vector3 max{ std::numeric_limits<float>::lowest() };

		void Add(const Vector3& point)
		{
			min = { std::min(min.x, point.x), std::min(min.y, point.y), std::min(min.z, point.z) };
			max = { std::max(max.x, point.x), std::max(max.y, point.y), std::max(max.z, point.z) };
		}

		void Add(const AABB& box)
		{
			Add(box.Min());
			Add(box.Max());
		}

		std::optional<AABB> GetBox() const
		{
			if (min.x > max.x) return std::nullopt;
			return AABB::FromMinMax(min, max);
		}
	};
}

void ModelBounds::Initialize(const ModelData& model)
{
	std::vector<Range> bones(model.skeleton.bones.size());
	Range fixed;
	for (const auto& meshData : model.meshData)
	{
		for (const BoneVertex& vertex : meshData.mesh.vertices)
		{
			bool hasBone = false;
			for (size_t i = 0; i < std::size(vertex.boneIndices); ++i)
			{
				const auto index = static_cast<size_t>(vertex.boneIndices[i]);
				if (vertex.boneWeights[i] <= 0.0f || index >= bones.size()) continue;
				bones[index].Add(vertex.position);
				hasBone = true;
			}
			if (!hasBone)
			{
				fixed.Add(vertex.position);
			}
		}
	}

	mFixedBox = fixed.GetBox();
	mBoneBoxes.clear();
	for (size_t i = 0; i < bones.size(); ++i)
	{
		if (const auto box = bones[i].GetBox())
		{
			mBoneBoxes.push_back({ i, *box });
		}
	}
}

std::optional<AABB> ModelBounds::GetBox(std::span<const Matrix4> boneMatrices) const
{
	Range range;
	if (mFixedBox)
	{
		range.Add(*mFixedBox);
	}
	for (const auto& [boneIndex, box] : mBoneBoxes)
	{
		// The matrices for the shader are transposed
		range.Add(boneIndex < boneMatrices.size() ? TransformBox(box, Transpose(boneMatrices[boneIndex])) : box);
	}
	return range.GetBox();
}

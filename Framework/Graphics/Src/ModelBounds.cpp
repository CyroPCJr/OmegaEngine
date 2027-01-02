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

	// TransformBox for a matrix that is ready for the shader, which is transposed. Bones do not change w.
	AABB TransformBoxTransposed(const AABB& box, const Matrix4& m)
	{
		const Vector3& c = box.center;
		const Vector3& e = box.extend;
		return
		{
			{
				m._11 * c.x + m._12 * c.y + m._13 * c.z + m._14,
				m._21 * c.x + m._22 * c.y + m._23 * c.z + m._24,
				m._31 * c.x + m._32 * c.y + m._33 * c.z + m._34
			},
			{
				Abs(m._11) * e.x + Abs(m._12) * e.y + Abs(m._13) * e.z,
				Abs(m._21) * e.x + Abs(m._22) * e.y + Abs(m._23) * e.z,
				Abs(m._31) * e.x + Abs(m._32) * e.y + Abs(m._33) * e.z
			}
		};
	}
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
		range.Add(boneIndex < boneMatrices.size() ? TransformBoxTransposed(box, boneMatrices[boneIndex]) : box);
	}
	return range.GetBox();
}

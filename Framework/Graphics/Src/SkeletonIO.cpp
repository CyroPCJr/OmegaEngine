#include "Precompiled.h"
#include "SkeletonIO.h"

using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	void WriteMatrix(FILE* file, const Matrix4& m)
	{
		fprintf(file, "%f %f %f %f\n", m._11, m._12, m._13, m._14);
		fprintf(file, "%f %f %f %f\n", m._21, m._22, m._23, m._24);
		fprintf(file, "%f %f %f %f\n", m._31, m._32, m._33, m._34);
		fprintf(file, "%f %f %f %f\n", m._41, m._42, m._43, m._44);
	}

	bool ReadMatrix(FILE* file, Matrix4& m)
	{
		return fscanf(file, "%f %f %f %f\n", &m._11, &m._12, &m._13, &m._14) == 4
			&& fscanf(file, "%f %f %f %f\n", &m._21, &m._22, &m._23, &m._24) == 4
			&& fscanf(file, "%f %f %f %f\n", &m._31, &m._32, &m._33, &m._34) == 4
			&& fscanf(file, "%f %f %f %f\n", &m._41, &m._42, &m._43, &m._44) == 4;
	}

}

void SkeletonIO::Write(FILE* file, const Skeleton& skeleton)
{
	const uint32_t skeletonCount = static_cast<uint32_t>(skeleton.bones.size());
	fprintf(file, "BonesCount: %d\n", skeletonCount);
	for (auto& bone : skeleton.bones)
	{
		fprintf(file, "%s\n", bone->name.c_str());
		fprintf(file, "Index: %d\n", bone->index);
		fprintf(file, "Parent Index: %d\n", bone->parentIndex);
		WriteMatrix(file, bone->toParentTransform);
		WriteMatrix(file, bone->offsetTransform);
		fprintf(file, "ChildCount: %d\n", static_cast<uint32_t>(bone->children.size()));
		for (auto& child : bone->children)
		{
			fprintf(file, "Child index: %d\n", child->index);
		}
	}
}

bool SkeletonIO::Read(FILE* file, Skeleton& skeleton)
{
	uint32_t boneCount = 0;
	if (fscanf(file, "BonesCount: %u\n", &boneCount) != 1) return false;
	skeleton.bones.clear();
	for (uint32_t i = 0; i < boneCount; ++i)
	{
		auto& bone = skeleton.bones.emplace_back(std::make_unique<Bone>());
		char name[128]{};
		if (fscanf(file, "%127s\n", name) != 1) return false;
		bone->name = name;

		uint32_t childCount = 0;
		if (fscanf(file, "Index: %d\n", &bone->index) != 1
			|| fscanf(file, "Parent Index: %d\n", &bone->parentIndex) != 1
			|| !ReadMatrix(file, bone->toParentTransform)
			|| !ReadMatrix(file, bone->offsetTransform)
			|| fscanf(file, "ChildCount: %u\n", &childCount) != 1)
		{
			return false;
		}

		for (uint32_t j = 0; j < childCount; ++j)
		{
			uint32_t childIndex = 0;
			if (fscanf(file, "Child index: %u\n", &childIndex) != 1) return false;
			bone->childIndices.push_back(childIndex);
		}
	}
	return true;
}

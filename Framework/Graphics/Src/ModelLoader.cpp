#include "Precompiled.h"
#include "ModelLoader.h"

#include "MeshIO.h"
#include "SkeletonIO.h"
#include "AnimationIO.h"

using namespace Omega::Graphics;
using Omega::Core::FileOpen;

void ModelLoader::LoadModel(const std::filesystem::path& fileName, ModelData& model)
{
	auto path = fileName;

	FILE* file = FileOpen(path.replace_extension("model"), "r");
	OMEGAASSERT(file != NULL, "[%s] Error to open file!", __FUNCTION__);

	uint32_t numMeshes = 0;
	fscanf(file, "MeshCount: %d\n", &numMeshes);
	model.meshData.resize(numMeshes);
	for (uint32_t i = 0; i < numMeshes; ++i)
	{
		fscanf(file, "MaterialIndex: %d\n", &model.meshData[i].materialIndex);
		MeshIO::Read(file, model.meshData[i].mesh);
	}

	fclose(file);

	file = FileOpen(path.replace_extension("materialData"), "r");
	OMEGAASSERT(file != NULL, "[%s] Error to open file!", __FUNCTION__);
	uint32_t numMaterial = 0;
	fscanf(file, "MaterialCount: %d\n", &numMaterial);

	model.materialData.resize(numMaterial);

	for (uint32_t i = 0; i < numMaterial; ++i)
	{
		char name[128]{};
		fscanf(file, "DiffuseMapName %127s\n", name);
		model.materialData[i].diffuseMapName = name;
		MeshIO::Read(file, model.materialData[i].material);
	}

	fclose(file);
}

void ModelLoader::LoadSkeleton(const std::filesystem::path& fileName, Skeleton& skeleton)
{
	auto path = fileName;
	
	FILE* file = FileOpen(path.replace_extension("skeleton"), "r");
	OMEGAASSERT(file != NULL, "[%s] Error to open file!", __FUNCTION__);
	uint32_t numBones = 0;
	fscanf(file, "BonesCount: %d\n", &numBones);
	skeleton.bones.resize(numBones);
	SkeletonIO::Read(file, skeleton);
	fclose(file);
	for (auto& bone : skeleton.bones)
	{
		if (bone->parentIndex != -1)
		{
			bone->parent = skeleton.bones[bone->parentIndex].get();
		}
		else
		{
			skeleton.root = bone.get();
		}
		bone->children.reserve(bone->childIndices.size());
		for (int childIndex : bone->childIndices)
		{
			bone->children.push_back(skeleton.bones[childIndex].get());
		}
	}

}

void ModelLoader::LoadAnimationSet(const std::filesystem::path& fileName, AnimationSet& animationSet)
{
	auto path = fileName;

	FILE* file = FileOpen(path.replace_extension("animset"), "r");
	OMEGAASSERT(file != NULL, "[%s] Error to open file", __FUNCTION__);

	uint32_t numClipCount = 0;

	fscanf(file, "ClipCount: %d\n", &numClipCount);
	animationSet.clips.resize(numClipCount);

	for (uint32_t i = 0; i < numClipCount; ++i)
	{
		auto clip = std::make_unique<AnimationClip>();
		char name[128]{};
		fscanf(file, "Name: %127s\n", name);
		clip->name = name;
		fscanf(file, "Duration: %f\n", &clip->duration);
		fscanf(file, "TickPerSecond: %f\n", &clip->tickPerSecond);
		animationSet.clips[i] = std::move(clip);
		AnimationIO::Read(file, *animationSet.clips[i]);
	}

	fclose(file);
}

#include "Precompiled.h"
#include "ModelLoader.h"

#include "MeshIO.h"
#include "SkeletonIO.h"
#include "AnimationIO.h"

using namespace Omega::Graphics;

namespace
{
	struct FileCloser
	{
		void operator()(FILE* file) const noexcept { fclose(file); }
	};
	using File = std::unique_ptr<FILE, FileCloser>;

	// ModelImporter ends every file with a new line. Without it, the last number can be incomplete
	// and still be read as a number.
	bool EndsWithNewLine(FILE* file)
	{
		const bool result = fseek(file, -1, SEEK_END) == 0 && fgetc(file) == '\n';
		rewind(file);
		return result;
	}

	// Opens the file and calls read, which returns false when the content is not valid.
	template <class ReadFunc>
	bool LoadFile(const std::filesystem::path& path, ReadFunc read)
	{
		const File file(Omega::Core::FileOpen(path, "r"));
		if (file == nullptr)
		{
			Omega::Core::DebugLog("[ModelLoader] Failed to open %s\n", path.string().c_str());
			return false;
		}
		if (!EndsWithNewLine(file.get()) || !read(file.get()))
		{
			Omega::Core::DebugLog("[ModelLoader] %s is incomplete or invalid. Convert the model again with ModelImporter.\n", path.string().c_str());
			return false;
		}
		return true;
	}

	bool ReadMeshes(FILE* file, ModelData& model)
	{
		uint32_t numMeshes = 0;
		if (fscanf(file, "MeshCount: %u\n", &numMeshes) != 1) return false;
		for (uint32_t i = 0; i < numMeshes; ++i)
		{
			auto& meshData = model.meshData.emplace_back();
			if (fscanf(file, "MaterialIndex: %u\n", &meshData.materialIndex) != 1) return false;
			if (!MeshIO::Read(file, meshData.mesh)) return false;
		}
		return true;
	}

	// Reads the materials after the meshes, to check that each mesh has its material
	bool ReadMaterials(FILE* file, ModelData& model)
	{
		uint32_t numMaterials = 0;
		if (fscanf(file, "MaterialCount: %u\n", &numMaterials) != 1) return false;
		for (uint32_t i = 0; i < numMaterials; ++i)
		{
			auto& materialData = model.materialData.emplace_back();
			char name[128]{};
			if (fscanf(file, "DiffuseMapName %127s\n", name) != 1) return false;
			if (std::string_view(name) != "<none>") // what ModelImporter writes for a material without a texture
			{
				materialData.diffuseMapName = name;
			}
			if (!MeshIO::Read(file, materialData.material)) return false;
		}
		return std::ranges::all_of(model.meshData, [&](const auto& meshData) { return meshData.materialIndex < numMaterials; });
	}

	// Turns the indices of the file into pointers
	bool ConnectBones(Skeleton& skeleton)
	{
		const auto& bones = skeleton.bones;
		const auto isBone = [&bones](int64_t index) { return index >= 0 && index < static_cast<int64_t>(bones.size()); };
		for (auto& bone : bones)
		{
			if (!isBone(bone->index)) return false;

			if (bone->parentIndex != -1)
			{
				if (!isBone(bone->parentIndex)) return false;
				bone->parent = bones[bone->parentIndex].get();
			}
			else
			{
				skeleton.root = bone.get();
			}

			bone->children.reserve(bone->childIndices.size());
			for (const uint32_t childIndex : bone->childIndices)
			{
				if (!isBone(childIndex)) return false;
				bone->children.push_back(bones[childIndex].get());
			}
		}
		return bones.empty() || skeleton.root != nullptr;
	}

	bool ReadClips(FILE* file, AnimationSet& animationSet)
	{
		uint32_t numClips = 0;
		if (fscanf(file, "ClipCount: %u\n", &numClips) != 1) return false;
		for (uint32_t i = 0; i < numClips; ++i)
		{
			auto& clip = animationSet.clips.emplace_back(std::make_unique<AnimationClip>());
			char name[128]{};
			if (fscanf(file, "Name: %127s\n", name) != 1) return false;
			clip->name = name;
			if (fscanf(file, "Duration: %f\n", &clip->duration) != 1
				|| fscanf(file, "TickPerSecond: %f\n", &clip->tickPerSecond) != 1
				|| !AnimationIO::Read(file, *clip))
			{
				return false;
			}
		}
		return true;
	}
}

bool ModelLoader::LoadModel(const std::filesystem::path& fileName, ModelData& model)
{
	model.meshData.clear();
	model.materialData.clear();

	auto path = fileName;
	if (LoadFile(path.replace_extension("model"), [&](FILE* file) { return ReadMeshes(file, model); })
		&& LoadFile(path.replace_extension("materialData"), [&](FILE* file) { return ReadMaterials(file, model); }))
	{
		return true;
	}

	model.meshData.clear();
	model.materialData.clear();
	return false;
}

bool ModelLoader::LoadSkeleton(const std::filesystem::path& fileName, Skeleton& skeleton)
{
	skeleton = {};

	auto path = fileName;
	if (LoadFile(path.replace_extension("skeleton"), [&](FILE* file) { return SkeletonIO::Read(file, skeleton) && ConnectBones(skeleton); }))
	{
		return true;
	}

	skeleton = {};
	return false;
}

bool ModelLoader::LoadAnimationSet(const std::filesystem::path& fileName, AnimationSet& animationSet)
{
	animationSet.clips.clear();

	auto path = fileName;
	if (LoadFile(path.replace_extension("animset"), [&](FILE* file) { return ReadClips(file, animationSet); }))
	{
		return true;
	}

	animationSet.clips.clear();
	return false;
}

bool ModelLoader::AddAnimations(const std::filesystem::path& fileName, ModelData& model)
{
	Skeleton skeleton;
	AnimationSet animationSet;
	if (!LoadSkeleton(fileName, skeleton) || !LoadAnimationSet(fileName, animationSet)) return false;

	bool anyMatch = false;
	for (auto& clip : animationSet.clips)
	{
		Animations boneAnimations(model.skeleton.bones.size());
		for (const auto& bone : skeleton.bones)
		{
			const auto index = static_cast<size_t>(bone->index);
			if (index >= clip->boneAnimations.size() || clip->boneAnimations[index] == nullptr) continue;

			if (const Bone* target = FindBone(model.skeleton, bone->name.c_str()))
			{
				boneAnimations[target->index] = std::move(clip->boneAnimations[index]);
				anyMatch = true;
			}
		}
		clip->boneAnimations = std::move(boneAnimations);
	}
	if (!anyMatch)
	{
		Omega::Core::DebugLog("[ModelLoader] The animations of %s are for another skeleton.\n", fileName.string().c_str());
		return false;
	}

	std::ranges::move(animationSet.clips, std::back_inserter(model.animationSet.clips));
	return true;
}

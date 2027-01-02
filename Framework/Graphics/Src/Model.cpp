#include "Precompiled.h"
#include "Model.h"

#include "ModelLoader.h"

using namespace Omega::Graphics;

bool Model::Initialize(const std::filesystem::path& fileName)
{
	if (!ModelLoader::LoadModel(fileName, *this)
		|| !ModelLoader::LoadSkeleton(fileName, skeleton)
		|| !ModelLoader::LoadAnimationSet(fileName, animationSet))
	{
		static_cast<ModelData&>(*this) = {};
		return false;
	}

	bounds.Initialize(*this);
	meshBuffers.resize(meshData.size());
	for (size_t i = 0; i < meshData.size(); ++i)
	{
		meshBuffers[i].Initialize(meshData[i].mesh);
	}

	diffuseMaps.resize(materialData.size());
	for (size_t i = 0; i < materialData.size(); ++i)
	{
		if (const auto& name = materialData[i].diffuseMapName; !name.empty())
		{
			diffuseMaps[i] = std::make_unique<Texture>(fileName.parent_path() / name);
		}
		else
		{
			// White shows only the color of the material
			constexpr uint32_t WHITE = 0xffffffffu;
			diffuseMaps[i] = std::make_unique<Texture>(std::span(&WHITE, 1), 1, 1);
		}
	}
	return true;
}

void Model::Terminate()
{
	for (auto& buffer : meshBuffers)
	{
		buffer.Terminate();
	}
	meshBuffers.clear();
	diffuseMaps.clear(); // while there is still a GPU device
}

bool Model::IsVisible(const Omega::Math::Frustum& frustum, const Omega::Math::Matrix4& world, std::span<const Omega::Math::Matrix4> boneMatrices) const
{
	const auto box = bounds.GetBox(boneMatrices);
	return box && Omega::Math::Intersect(frustum, Omega::Math::TransformBox(*box, world));
}

void Model::Draw() const
{
	for (size_t i = 0; i < meshBuffers.size(); ++i)
	{
		const auto& diffuseMap = diffuseMaps[meshData[i].materialIndex];
		diffuseMap->BindVS();
		diffuseMap->BindPS();
		meshBuffers[i].Draw();
	}
}

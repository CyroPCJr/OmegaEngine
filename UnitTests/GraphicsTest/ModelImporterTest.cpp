#include <Graphics/Inc/ModelLoader.h>
#include <gtest/gtest.h>

using namespace Omega;
using namespace Omega::Graphics;

// Compares the files that ModelImporter writes on this platform with the ones in Assets,
// which were converted from the same .fbx on Windows. The last decimal can be rounded
// differently, because the compiler and the Assimp version are not the same.
namespace GraphicsTest
{
	constexpr float kTolerance = 0.00001f;

	ModelData Load(const std::filesystem::path& fileName)
	{
		ModelData model;
		ModelLoader::LoadModel(fileName, model);
		ModelLoader::LoadSkeleton(fileName, model.skeleton);
		ModelLoader::LoadAnimationSet(fileName, model.animationSet);
		return model;
	}

	void ExpectNear(const Math::Vector3& a, const Math::Vector3& b)
	{
		ASSERT_NEAR(a.x, b.x, kTolerance);
		ASSERT_NEAR(a.y, b.y, kTolerance);
		ASSERT_NEAR(a.z, b.z, kTolerance);
	}

	class ModelImporterTest : public ::testing::Test
	{
	protected:
		static void SetUpTestSuite()
		{
			ASSERT_TRUE(std::filesystem::exists(OMEGA_CONVERTED_MODEL)) << "ModelImporter did not write the model";
			sConverted = std::make_unique<ModelData>(Load(OMEGA_CONVERTED_MODEL));
			sExpected = std::make_unique<ModelData>(Load(OMEGA_EXPECTED_MODEL));
		}

		static void TearDownTestSuite()
		{
			sConverted.reset();
			sExpected.reset();
		}

		void SetUp() override { ASSERT_TRUE(sConverted && sExpected); }

		static inline std::unique_ptr<ModelData> sConverted;
		static inline std::unique_ptr<ModelData> sExpected;
	};

	TEST_F(ModelImporterTest, TestMeshes)
	{
		ASSERT_FALSE(sExpected->meshData.empty());
		ASSERT_EQ(sConverted->meshData.size(), sExpected->meshData.size());
		for (size_t i = 0; i < sExpected->meshData.size(); ++i)
		{
			const auto& converted = sConverted->meshData[i];
			const auto& expected = sExpected->meshData[i];
			EXPECT_EQ(converted.materialIndex, expected.materialIndex);
			EXPECT_EQ(converted.mesh.indices, expected.mesh.indices);
			ASSERT_EQ(converted.mesh.vertices.size(), expected.mesh.vertices.size());
			for (size_t v = 0; v < expected.mesh.vertices.size(); ++v)
			{
				const auto& a = converted.mesh.vertices[v];
				const auto& b = expected.mesh.vertices[v];
				ASSERT_NO_FATAL_FAILURE(ExpectNear(a.position, b.position));
				ASSERT_NO_FATAL_FAILURE(ExpectNear(a.normal, b.normal));
				ASSERT_NEAR(a.texcoord.x, b.texcoord.x, kTolerance);
				ASSERT_NEAR(a.texcoord.y, b.texcoord.y, kTolerance);
				for (int w = 0; w < 4; ++w)
				{
					ASSERT_EQ(a.boneIndices[w], b.boneIndices[w]);
					ASSERT_NEAR(a.boneWeights[w], b.boneWeights[w], kTolerance);
				}
			}
		}
	}

	TEST_F(ModelImporterTest, TestMaterials)
	{
		ASSERT_FALSE(sExpected->materialData.empty());
		ASSERT_EQ(sConverted->materialData.size(), sExpected->materialData.size());
		for (size_t i = 0; i < sExpected->materialData.size(); ++i)
		{
			EXPECT_EQ(sConverted->materialData[i].diffuseMapName, sExpected->materialData[i].diffuseMapName);
			EXPECT_NEAR(sConverted->materialData[i].material.power, sExpected->materialData[i].material.power, kTolerance);
		}
	}

	TEST_F(ModelImporterTest, TestEmbeddedTexture)
	{
		const auto convertedFolder = std::filesystem::path(OMEGA_CONVERTED_MODEL).parent_path();
		const auto expectedFolder = std::filesystem::path(OMEGA_EXPECTED_MODEL).parent_path();
		const std::string name = sExpected->materialData.front().diffuseMapName;
		ASSERT_TRUE(std::filesystem::exists(convertedFolder / name));
		EXPECT_EQ(std::filesystem::file_size(convertedFolder / name), std::filesystem::file_size(expectedFolder / name));
	}

	TEST_F(ModelImporterTest, TestSkeleton)
	{
		const auto& converted = sConverted->skeleton.bones;
		const auto& expected = sExpected->skeleton.bones;
		ASSERT_FALSE(expected.empty());
		ASSERT_EQ(converted.size(), expected.size());
		for (size_t i = 0; i < expected.size(); ++i)
		{
			EXPECT_EQ(converted[i]->name, expected[i]->name);
			EXPECT_EQ(converted[i]->parentIndex, expected[i]->parentIndex);
			EXPECT_EQ(converted[i]->childIndices, expected[i]->childIndices);
		}
	}

	TEST_F(ModelImporterTest, TestAnimations)
	{
		ASSERT_EQ(sConverted->animationSet.clips.size(), 1u);
		ASSERT_EQ(sExpected->animationSet.clips.size(), 1u);
		const auto& converted = *sConverted->animationSet.clips.front();
		const auto& expected = *sExpected->animationSet.clips.front();
		EXPECT_EQ(converted.name, expected.name);
		EXPECT_FLOAT_EQ(converted.duration, expected.duration);
		EXPECT_FLOAT_EQ(converted.tickPerSecond, expected.tickPerSecond);
		ASSERT_EQ(converted.boneAnimations.size(), expected.boneAnimations.size());
		for (size_t i = 0; i < expected.boneAnimations.size(); ++i)
		{
			ASSERT_EQ(converted.boneAnimations[i] != nullptr, expected.boneAnimations[i] != nullptr);
			if (expected.boneAnimations[i])
			{
				for (const float time : { 0.0f, 25.5f, 80.0f })
				{
					ASSERT_NO_FATAL_FAILURE(ExpectNear(
						converted.boneAnimations[i]->GetPositionOptimized(time),
						expected.boneAnimations[i]->GetPositionOptimized(time)));
				}
			}
		}
	}
}

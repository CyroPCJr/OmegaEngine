#include <Core/Inc/Core.h>
#include <Graphics/Inc/ModelLoader.h>
#include <gtest/gtest.h>

#include <fstream>

using namespace Omega::Graphics;

namespace GraphicsTest
{
	// Copies a real model to the temporary folder, so that each test can damage its files
	class ModelLoaderTest : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			// CTest can run the tests at the same time, so each one has its own folder
			const std::string testName = testing::UnitTest::GetInstance()->current_test_info()->name();
			mFolder = std::filesystem::temp_directory_path() / ("OmegaModelLoaderTest" + testName);
			std::filesystem::create_directories(mFolder);
			for (const char* extension : { "model", "materialData", "skeleton", "animset" })
			{
				Write(extension, ReadAsset(extension));
			}
		}

		void TearDown() override { std::filesystem::remove_all(mFolder); }

		static std::string ReadAsset(const char* extension)
		{
			std::ifstream file(std::filesystem::path(OMEGA_EXPECTED_MODEL).replace_extension(extension), std::ios::binary);
			return { std::istreambuf_iterator<char>(file), {} };
		}

		void Write(const char* extension, const std::string& text) const
		{
			std::ofstream(GetFileName().replace_extension(extension), std::ios::binary) << text;
		}

		// Changes the first line that starts with the given text
		void ReplaceLine(const char* extension, const std::string& start, const std::string& newLine) const
		{
			std::string text = ReadAsset(extension);
			const size_t begin = text.find(start);
			ASSERT_NE(begin, std::string::npos);
			text.replace(begin, text.find_first_of("\r\n", begin) - begin, newLine);
			Write(extension, text);
		}

		std::filesystem::path GetFileName() const { return mFolder / "Test.model"; }

		bool LoadModel()
		{
			const bool result = ModelLoader::LoadModel(GetFileName(), mModel);
			EXPECT_EQ(result, !mModel.meshData.empty());
			EXPECT_EQ(result, !mModel.materialData.empty());
			return result;
		}

		bool LoadSkeleton()
		{
			const bool result = ModelLoader::LoadSkeleton(GetFileName(), mModel.skeleton);
			EXPECT_EQ(result, !mModel.skeleton.bones.empty());
			EXPECT_EQ(result, mModel.skeleton.root != nullptr);
			return result;
		}

		bool LoadAnimationSet()
		{
			const bool result = ModelLoader::LoadAnimationSet(GetFileName(), mModel.animationSet);
			EXPECT_EQ(result, !mModel.animationSet.clips.empty());
			return result;
		}

		// Cuts the file in several places. The last one removes only the final line break.
		template <class LoadFunc>
		void ExpectCutFileFails(const char* extension, LoadFunc load)
		{
			ASSERT_TRUE(load());
			const std::string text = ReadAsset(extension);
			const size_t withoutLineBreak = text.find_last_not_of("\r\n") + 1;
			for (const size_t size : { size_t{ 0 }, size_t{ 5 }, text.size() / 10, text.size() / 3, text.size() / 2, text.size() - text.size() / 10, withoutLineBreak - 1, withoutLineBreak })
			{
				Write(extension, text.substr(0, size));
				EXPECT_FALSE(load()) << size << " of " << text.size() << " bytes of ." << extension;
			}
		}

		std::filesystem::path mFolder;
		ModelData mModel;
	};

	TEST_F(ModelLoaderTest, LoadsEveryModelOfAssets)
	{
		const auto models = std::filesystem::path(OMEGA_EXPECTED_MODEL).parent_path().parent_path();
		int count = 0;
		for (const auto& entry : std::filesystem::recursive_directory_iterator(models))
		{
			// The tank has no skeleton. It is loaded from the .obj file.
			if (entry.path().extension() == ".skeleton")
			{
				ModelData model;
				EXPECT_TRUE(ModelLoader::LoadModel(entry.path(), model)) << entry.path();
				EXPECT_TRUE(ModelLoader::LoadSkeleton(entry.path(), model.skeleton)) << entry.path();
				EXPECT_TRUE(ModelLoader::LoadAnimationSet(entry.path(), model.animationSet)) << entry.path();
				++count;
			}
		}
		EXPECT_EQ(count, 7);
	}

	TEST_F(ModelLoaderTest, ReadsMaterialWithoutTexture)
	{
		ASSERT_TRUE(LoadModel());
		EXPECT_FALSE(mModel.materialData.front().diffuseMapName.empty());
		ReplaceLine("materialData", "DiffuseMapName", "DiffuseMapName <none>");
		ASSERT_TRUE(LoadModel());
		EXPECT_TRUE(mModel.materialData.front().diffuseMapName.empty());
	}

	TEST_F(ModelLoaderTest, RejectsCutModel)
	{
		ExpectCutFileFails("model", [this] { return LoadModel(); });
	}

	TEST_F(ModelLoaderTest, RejectsCutMaterials)
	{
		ExpectCutFileFails("materialData", [this] { return LoadModel(); });
	}

	TEST_F(ModelLoaderTest, RejectsCutSkeleton)
	{
		ExpectCutFileFails("skeleton", [this] { return LoadSkeleton(); });
	}

	TEST_F(ModelLoaderTest, RejectsCutAnimationSet)
	{
		ExpectCutFileFails("animset", [this] { return LoadAnimationSet(); });
	}

	TEST_F(ModelLoaderTest, RejectsMissingFiles)
	{
		std::filesystem::remove_all(mFolder);
		EXPECT_FALSE(LoadModel());
		EXPECT_FALSE(LoadSkeleton());
		EXPECT_FALSE(LoadAnimationSet());
	}

	TEST_F(ModelLoaderTest, RejectsIndicesOutsideTheModel)
	{
		ReplaceLine("model", "MaterialIndex:", "MaterialIndex: 1000");
		EXPECT_FALSE(LoadModel());

		ReplaceLine("skeleton", "Child index:", "Child index: 1000");
		EXPECT_FALSE(LoadSkeleton());
		ReplaceLine("skeleton", "Parent Index: 0", "Parent Index: 1000");
		EXPECT_FALSE(LoadSkeleton());
		ReplaceLine("skeleton", "Parent Index: 0", "Parent Index: -2");
		EXPECT_FALSE(LoadSkeleton());
	}

	TEST_F(ModelLoaderTest, RejectsWrongCounts)
	{
		ReplaceLine("model", "VerticesCount:", "VerticesCount: 4294967295");
		EXPECT_FALSE(LoadModel());
		ReplaceLine("model", "IndexCount:", "IndexCount: 4");
		EXPECT_FALSE(LoadModel());
		ReplaceLine("skeleton", "BonesCount:", "BonesCount: 4294967295");
		EXPECT_FALSE(LoadSkeleton());
		ReplaceLine("animset", "PositionCount:", "PositionCount: 4294967295");
		EXPECT_FALSE(LoadAnimationSet());
	}

	TEST_F(ModelLoaderTest, RejectsRotationsWithoutW)
	{
		ReplaceLine("animset", "Rotation/Time:", "Rotation/Time: 0.1 0.2 0.3 0.00");
		EXPECT_FALSE(LoadAnimationSet());
	}
}

#include <Core/Inc/Core.h>
#include <Graphics/Inc/MeshIO.h>
#include <gtest/gtest.h>

using namespace Omega::Graphics;

namespace GraphicsTest
{
	// The parameter is true for binary
	class MeshIOTest : public ::testing::TestWithParam<bool>
	{
	protected:
		void SetUp() override
		{
			mFile = std::tmpfile(); // always binary
			ASSERT_NE(mFile, nullptr);
		}

		void TearDown() override
		{
			if (mFile != nullptr) fclose(mFile);
		}

		static SkinnedMesh CreateMesh()
		{
			SkinnedMesh mesh;
			for (int i = 0; i < 4; ++i)
			{
				const auto value = static_cast<float>(i);
				BoneVertex& vertex = mesh.vertices.emplace_back();
				vertex.position = { value, 0.5f, -value };
				vertex.normal = { 0.0f, 1.0f, 0.0f };
				vertex.tangent = { 1.0f, 0.0f, 0.0f };
				vertex.texcoord = { 0.25f, value };
				vertex.boneIndices[3] = 10 + i; // 10 is also the line break
				vertex.boneWeights[3] = 0.75f;
			}
			mesh.indices = { 0, 1, 2, 2, 1, 3 };
			return mesh;
		}

		FILE* mFile = nullptr;
	};

	TEST_P(MeshIOTest, ReadsWhatItWrote)
	{
		// Two in the same file, as in a model
		const SkinnedMesh mesh = CreateMesh();
		MeshIO::Write(mFile, mesh, GetParam());
		MeshIO::Write(mFile, mesh, GetParam());
		rewind(mFile);
		for (int copy = 0; copy < 2; ++copy)
		{
			SkinnedMesh result;
			ASSERT_TRUE(MeshIO::Read(mFile, result, GetParam()));
			EXPECT_EQ(result.indices, mesh.indices);
			ASSERT_EQ(result.vertices.size(), mesh.vertices.size());
			for (size_t i = 0; i < mesh.vertices.size(); ++i)
			{
				EXPECT_EQ(result.vertices[i].position.x, mesh.vertices[i].position.x);
				EXPECT_EQ(result.vertices[i].texcoord.y, mesh.vertices[i].texcoord.y);
				EXPECT_EQ(result.vertices[i].boneIndices[3], mesh.vertices[i].boneIndices[3]);
				EXPECT_EQ(result.vertices[i].boneWeights[3], 0.75f);
			}
		}
	}

	TEST_P(MeshIOTest, RejectsIndicesOutsideTheMesh)
	{
		SkinnedMesh mesh = CreateMesh();
		mesh.indices.back() = 4;
		MeshIO::Write(mFile, mesh, GetParam());
		rewind(mFile);
		SkinnedMesh result;
		EXPECT_FALSE(MeshIO::Read(mFile, result, GetParam()));
	}

	TEST_P(MeshIOTest, RejectsEmptyFile)
	{
		SkinnedMesh result;
		EXPECT_FALSE(MeshIO::Read(mFile, result, GetParam()));
	}

	INSTANTIATE_TEST_SUITE_P(TextAndBinary, MeshIOTest, ::testing::Bool());
}

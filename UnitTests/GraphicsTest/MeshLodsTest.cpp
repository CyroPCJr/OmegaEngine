#include <Core/Inc/Core.h>
#include <Graphics/Inc/Graphics.h>
#include <gtest/gtest.h>

#include <set>

using namespace Omega::Graphics;
using namespace Omega::Math;

namespace GraphicsTest
{
	namespace
	{
		// Flat, so it loses most of the triangles without changing. The height makes waves, which it cannot lose.
		SkinnedMesh CreateGrid(uint32_t size, float height)
		{
			SkinnedMesh mesh;
			for (uint32_t y = 0; y <= size; ++y)
			{
				for (uint32_t x = 0; x <= size; ++x)
				{
					BoneVertex& vertex = mesh.vertices.emplace_back();
					vertex.position = { static_cast<float>(x), height * sinf(static_cast<float>(x)) * sinf(static_cast<float>(y)), static_cast<float>(y) };
					vertex.normal = Vector3::YAxis;
				}
			}
			for (uint32_t y = 0; y < size; ++y)
			{
				for (uint32_t x = 0; x < size; ++x)
				{
					const uint32_t i = y * (size + 1) + x;
					mesh.indices.insert(mesh.indices.end(), { i, i + size + 1, i + 1, i + 1, i + size + 1, i + size + 2 });
				}
			}
			return mesh;
		}

		// The triangles in any order, each one starting at its smallest index
		std::multiset<std::array<uint32_t, 3>> GetTriangles(std::span<const uint32_t> indices)
		{
			std::multiset<std::array<uint32_t, 3>> triangles;
			for (size_t i = 0; i < indices.size(); i += 3)
			{
				std::array<uint32_t, 3> triangle{ indices[i], indices[i + 1], indices[i + 2] };
				std::ranges::rotate(triangle, std::ranges::min_element(triangle));
				triangles.insert(triangle);
			}
			return triangles;
		}
	}

	TEST(MeshLodsTest, EmptyMeshDrawsNothing)
	{
		MeshLods lods;
		EXPECT_EQ(lods.Select(1.0f).indexCount, 0u);
		EXPECT_EQ(lods.SelectDepth(1.0f).indexCount, 0u);
		lods.Initialize({});
		EXPECT_EQ(lods.Select(1.0f).indexCount, 0u);
		EXPECT_EQ(lods.SelectDepth(1.0f).indexCount, 0u);
	}

	TEST(MeshLodsTest, FirstLodHasTheSameTriangles)
	{
		const SkinnedMesh mesh = CreateGrid(20, 1.0f);
		MeshLods lods;
		lods.Initialize(mesh);
		const MeshLods::Lod& lod = lods.Select(0.0f);
		EXPECT_EQ(lod.error, 0.0f);
		EXPECT_EQ(GetTriangles(std::span(lods.GetIndices()).subspan(lod.firstIndex, lod.indexCount)), GetTriangles(mesh.indices));
	}

	TEST(MeshLodsTest, SmallMeshHasOneLod)
	{
		MeshLods lods;
		lods.Initialize(CreateGrid(4, 0.0f));
		EXPECT_EQ(lods.GetLods().size(), 1u);
		EXPECT_EQ(lods.Select(1000.0f).indexCount, 4u * 4u * 6u);
	}

	TEST(MeshLodsTest, FlatMeshLosesTrianglesWithoutError)
	{
		const SkinnedMesh mesh = CreateGrid(40, 0.0f);
		MeshLods lods;
		lods.Initialize(mesh);
		EXPECT_LE(lods.Select(0.001f).indexCount, mesh.indices.size() / 4);
		EXPECT_LE(lods.SelectDepth(0.001f).indexCount, mesh.indices.size() / 4);
	}

	TEST(MeshLodsTest, LargerErrorAllowsFewerTriangles)
	{
		ModelData model;
		ASSERT_TRUE(ModelLoader::LoadModel(OMEGA_EXPECTED_MODEL, model));
		for (const auto& meshData : model.meshData)
		{
			MeshLods lods;
			lods.Initialize(meshData.mesh);
			EXPECT_GT(lods.GetLods().size(), 1u);
			for (const auto& all : { lods.GetLods(), lods.GetDepthLods() })
			{
				EXPECT_EQ(all.front().indexCount, meshData.mesh.indices.size());
				EXPECT_EQ(all.front().error, 0.0f);
				for (size_t i = 1; i < all.size(); ++i)
				{
					EXPECT_LT(all[i].indexCount, all[i - 1].indexCount);
					EXPECT_GE(all[i].error, all[i - 1].error);
				}
				for (const MeshLods::Lod& lod : all)
				{
					EXPECT_EQ(lod.indexCount % 3, 0u);
					ASSERT_LE(size_t{ lod.firstIndex } + lod.indexCount, lods.GetIndices().size());
				}
			}
			EXPECT_TRUE(std::ranges::all_of(lods.GetIndices(), [&](uint32_t index) { return index < meshData.mesh.vertices.size(); }));

			const float error = lods.GetLods()[1].error;
			EXPECT_EQ(&lods.Select(error), &lods.GetLods()[1]);
			EXPECT_EQ(&lods.Select(error * 0.99f), &lods.GetLods()[0]);
			EXPECT_EQ(&lods.Select(1000000.0f), &lods.GetLods().back());
		}
	}

	TEST(MeshLodsTest, DepthJoinsVerticesThatDifferOnlyInTheNormal)
	{
		SkinnedMesh mesh;
		mesh.vertices.resize(6);
		mesh.vertices[1].position = mesh.vertices[3].position = Vector3::XAxis;
		mesh.vertices[2].position = mesh.vertices[4].position = Vector3::YAxis;
		mesh.vertices[5].position = Vector3::One;
		mesh.vertices[3].normal = Vector3::ZAxis;
		mesh.vertices[4].boneIndices[0] = 1; // another bone can move it away from the vertex 2
		mesh.indices = { 0, 1, 2, 3, 5, 4 };
		MeshLods lods;
		lods.Initialize(mesh);

		const auto getVertices = [&lods](const MeshLods::Lod& lod)
		{
			const auto indices = std::span(lods.GetIndices()).subspan(lod.firstIndex, lod.indexCount);
			return std::set<uint32_t>(indices.begin(), indices.end());
		};
		EXPECT_EQ(getVertices(lods.Select(0.0f)).size(), 6u);
		EXPECT_EQ(getVertices(lods.SelectDepth(0.0f)), (std::set<uint32_t>{ 0, 1, 2, 4, 5 }));
	}
}

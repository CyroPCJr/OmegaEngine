#include <Graphics/Inc/MeshBuilder.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <map>

using namespace Omega::Graphics;
using namespace Omega::Math;

namespace GraphicsTest
{
	TEST(MeshBuilderTest, CubeCoversEveryFaceOnce)
	{
		const MeshPX cube = MeshBuilder::CreateCubePX();
		ASSERT_EQ(cube.indices.size(), 36u);

		// Every face has four vertices of its own
		std::map<uint32_t, Vector3> areaByFace;
		for (size_t i = 0; i < cube.indices.size(); i += 3)
		{
			const uint32_t face = cube.indices[i] / 4;
			ASSERT_EQ(cube.indices[i + 1] / 4, face);
			ASSERT_EQ(cube.indices[i + 2] / 4, face);

			const Vector3& a = cube.vertices[cube.indices[i]].position;
			const Vector3& b = cube.vertices[cube.indices[i + 1]].position;
			const Vector3& c = cube.vertices[cube.indices[i + 2]].position;
			// Clockwise triangles are the visible ones, so the normal points out of the cube
			const Vector3 normal = Cross(b - a, c - a);
			EXPECT_GT(Dot(normal, a + b + c), 0.0f) << "triangle " << i / 3;
			areaByFace[face] += normal * 0.5f;
		}

		ASSERT_EQ(areaByFace.size(), 6u);
		for (const auto& [face, area] : areaByFace)
		{
			EXPECT_FLOAT_EQ(Magnitude(area), 4.0f) << "face " << face;
		}

		// Two copies of the same triangle have the right area, but leave one corner out
		for (uint32_t vertex = 0; vertex < cube.vertices.size(); ++vertex)
		{
			EXPECT_NE(std::ranges::find(cube.indices, vertex), cube.indices.end()) << "vertex " << vertex;
		}
	}

	TEST(MeshBuilderTest, PlaneCoversItsAreaOnce)
	{
		const Mesh plane = MeshBuilder::CreatePlane(10.0f, 5, 5);
		ASSERT_EQ(plane.vertices.size(), 25u);
		ASSERT_EQ(plane.indices.size(), 4u * 4u * 6u);

		float area = 0.0f;
		for (size_t i = 0; i < plane.indices.size(); i += 3)
		{
			ASSERT_LT(std::max({ plane.indices[i], plane.indices[i + 1], plane.indices[i + 2] }), plane.vertices.size()) << "triangle " << i / 3;
			const Vector3& a = plane.vertices[plane.indices[i]].position;
			const Vector3& b = plane.vertices[plane.indices[i + 1]].position;
			const Vector3& c = plane.vertices[plane.indices[i + 2]].position;
			const Vector3 normal = Cross(b - a, c - a);
			EXPECT_GT(normal.y, 0.0f) << "triangle " << i / 3;
			area += Magnitude(normal) * 0.5f;
		}
		EXPECT_NEAR(area, 100.0f, 0.001f);
	}

	TEST(MeshBuilderTest, SkinnedMeshHasNoWeights)
	{
		const Mesh plane = MeshBuilder::CreatePlane(10.0f, 2, 2);
		const SkinnedMesh skinned = MeshBuilder::ToSkinnedMesh(plane);

		EXPECT_EQ(skinned.indices, plane.indices);
		ASSERT_EQ(skinned.vertices.size(), plane.vertices.size());
		for (size_t i = 0; i < plane.vertices.size(); ++i)
		{
			EXPECT_FLOAT_EQ(skinned.vertices[i].position.x, plane.vertices[i].position.x);
			EXPECT_FLOAT_EQ(skinned.vertices[i].normal.y, plane.vertices[i].normal.y);
			EXPECT_FLOAT_EQ(skinned.vertices[i].tangent.x, plane.vertices[i].tangent.x);
			EXPECT_FLOAT_EQ(skinned.vertices[i].texcoord.y, plane.vertices[i].texcoord.y);
			for (const float weight : skinned.vertices[i].boneWeights)
			{
				EXPECT_EQ(weight, 0.0f);
			}
		}
	}
}

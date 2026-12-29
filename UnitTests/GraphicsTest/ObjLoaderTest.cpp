#include <Core/Inc/Core.h>
#include <Graphics/Inc/Graphics.h>
#include <gtest/gtest.h>

#include <fstream>

using namespace Omega::Graphics;

namespace GraphicsTest
{
	TEST(ObjLoaderTest, ReadsTrianglesAndQuads)
	{
		const auto path = std::filesystem::temp_directory_path() / "OmegaObjLoaderTest.obj";
		std::ofstream(path) <<
			"# only a comment\n"
			"v 0 0 0\nv 2 0 0\nv 2 2 0\nv 0 2 0\n"
			"vt 0 0\nvt 1 0.25\n"
			"vn 0 0 1\nvn 0 1 0\n"
			"f 1/1/1 2/2/2 3/1/1 4/2/1\n"
			"f 3/2/2 2/1/1 1/1/1\n";
		Mesh mesh;
		ObjLoader::Load(path, 0.5f, mesh);
		std::filesystem::remove(path);

		// The quad becomes two triangles
		ASSERT_EQ(mesh.vertices.size(), 9u);
		ASSERT_EQ(mesh.indices.size(), 9u);
		EXPECT_EQ(mesh.indices.back(), 8u);
		EXPECT_FLOAT_EQ(mesh.vertices[1].position.x, 1.0f);
		EXPECT_FLOAT_EQ(mesh.vertices[1].normal.y, 1.0f);
		EXPECT_FLOAT_EQ(mesh.vertices[1].texcoord.y, 0.75f); // the V of the file goes up
		EXPECT_FLOAT_EQ(mesh.vertices[5].position.y, 1.0f);
		EXPECT_FLOAT_EQ(mesh.vertices[5].position.x, 0.0f);
		EXPECT_FLOAT_EQ(mesh.vertices[6].texcoord.x, 1.0f);
	}
}

#include <Core/Inc/Core.h>
#include <Graphics/Inc/Graphics.h>
#include <gtest/gtest.h>

using namespace Omega::Graphics;
using namespace Omega::Math;

namespace GraphicsTest
{
	TEST(ModelBoundsTest, EmptyModelHasNoBox)
	{
		ModelBounds bounds;
		EXPECT_FALSE(bounds.GetBox().has_value());
		bounds.Initialize({});
		EXPECT_FALSE(bounds.GetBox().has_value());
		EXPECT_FALSE(Model().IsVisible(Frustum::FromViewProjection(Matrix4::Identity), Matrix4::Identity));
	}

	TEST(ModelBoundsTest, VerticesWithoutBonesStay)
	{
		ModelData model;
		auto& vertices = model.meshData.emplace_back().mesh.vertices;
		vertices.resize(2);
		vertices[0].position = { -1.0f, 0.0f, 2.0f };
		vertices[1].position = { 3.0f, 4.0f, 2.0f };
		ModelBounds bounds;
		bounds.Initialize(model);
		const Matrix4 moved = Transpose(Matrix4::Translation({ 100.0f, 0.0f, 0.0f }));
		const auto box = bounds.GetBox({ &moved, 1 });
		ASSERT_TRUE(box.has_value());
		EXPECT_EQ(box->center.x, 1.0f);
		EXPECT_EQ(box->center.y, 2.0f);
		EXPECT_EQ(box->center.z, 2.0f);
		EXPECT_EQ(box->extend.x, 2.0f);
		EXPECT_EQ(box->extend.z, 0.0f);
	}

	// Moves the vertices as the shader does, and compares them with the box
	TEST(ModelBoundsTest, AnimatedModelStaysInsideItsBox)
	{
		ModelData model;
		ASSERT_TRUE(ModelLoader::LoadModel(OMEGA_EXPECTED_MODEL, model));
		ASSERT_TRUE(ModelLoader::LoadSkeleton(OMEGA_EXPECTED_MODEL, model.skeleton));
		ASSERT_TRUE(ModelLoader::LoadAnimationSet(OMEGA_EXPECTED_MODEL, model.animationSet));
		ModelBounds bounds;
		bounds.Initialize(model);

		std::vector<Matrix4> bones(model.skeleton.bones.size());
		for (const float time : { 0.0f, 25.0f, 50.0f, 75.0f, 100.0f })
		{
			UpdateAnimationPose(model.skeleton.root, bones, time, true, *model.animationSet.clips[0]);
			const auto box = bounds.GetBox(bones);
			ASSERT_TRUE(box.has_value());
			const Vector3 min = box->Min();
			const Vector3 max = box->Max();

			Vector3 realMin{ 10000.0f };
			Vector3 realMax{ -10000.0f };
			for (const auto& meshData : model.meshData)
			{
				for (const BoneVertex& vertex : meshData.mesh.vertices)
				{
					Vector3 position = Vector3::Zero;
					float weights = 0.0f;
					for (size_t i = 0; i < 4; ++i)
					{
						if (vertex.boneWeights[i] <= 0.0f) continue;
						position += TransformCoord(vertex.position, Transpose(bones[vertex.boneIndices[i]])) * vertex.boneWeights[i];
						weights += vertex.boneWeights[i];
					}
					ASSERT_GT(weights, 0.0f);
					position = position * (1.0f / weights);
					realMin = { Min(realMin.x, position.x), Min(realMin.y, position.y), Min(realMin.z, position.z) };
					realMax = { Max(realMax.x, position.x), Max(realMax.y, position.y), Max(realMax.z, position.z) };
				}
			}

			constexpr float tolerance = 0.01f; // the model is about 180 units tall
			EXPECT_GE(realMin.x, min.x - tolerance) << time;
			EXPECT_GE(realMin.y, min.y - tolerance) << time;
			EXPECT_GE(realMin.z, min.z - tolerance) << time;
			EXPECT_LE(realMax.x, max.x + tolerance) << time;
			EXPECT_LE(realMax.y, max.y + tolerance) << time;
			EXPECT_LE(realMax.z, max.z + tolerance) << time;
			// A box that is too large would hide nothing
			EXPECT_LT(Magnitude(max - min), 1.5f * Magnitude(realMax - realMin)) << time;
		}
	}
}

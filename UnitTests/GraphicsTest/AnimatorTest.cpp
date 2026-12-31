#include <Core/Inc/Core.h>
#include <Graphics/Inc/Graphics.h>
#include <gtest/gtest.h>

using namespace Omega::Graphics;
using namespace Omega::Math;

namespace GraphicsTest
{
	// A root with an arm. The clips move the arm along X: the first one stays at 0, the second one goes from 10 to 20
	// in one second, and the third one stays at 100. There are 10 ticks in a second.
	class AnimatorTest : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			auto& bones = mModel.skeleton.bones;
			for (int i = 0; i < 2; ++i)
			{
				bones.push_back(std::make_unique<Bone>());
				bones[i]->index = i;
			}
			bones[0]->name = "Root";
			bones[1]->name = "Arm";
			bones[1]->parent = bones[0].get();
			bones[0]->children.push_back(bones[1].get());
			bones[0]->toParentTransform = Matrix4::Translation({ 0.0f, 5.0f, 0.0f });
			mModel.skeleton.root = bones[0].get();

			AddClip({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f });
			AddClip({ 10.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f });
			AddClip({ 100.0f, 0.0f, 0.0f }, { 100.0f, 0.0f, 0.0f });
			mAnimator.Initialize(mModel);
			mAnimator.ShowSkeleton(true); // matrices that are not for the shader, so they are easy to read
		}

		void AddClip(const Vector3& begin, const Vector3& end)
		{
			auto& clip = mModel.animationSet.clips.emplace_back(std::make_unique<AnimationClip>());
			clip->duration = 10.0f;
			clip->tickPerSecond = 10.0f;
			clip->boneAnimations.resize(2);
			clip->boneAnimations[1] = std::make_unique<Animation>(AnimationBuilder()
				.AddPositionKey(begin, 0.0f)
				.AddRotationKey(Quaternion::Identity, 0.0f)
				.AddScaleKey(Vector3::One, 0.0f)
				.AddPositionKey(end, 10.0f)
				.GetAnimation());
		}

		float GetArm() const
		{
			const Vector3 position = GetTranslation(mAnimator.GetBoneMatrices()[1]);
			EXPECT_NEAR(position.y, 5.0f, 0.0001f); // from the root
			return position.x;
		}

		Model mModel;
		Animator mAnimator;
	};

	TEST_F(AnimatorTest, ChangesAtOnceWithoutBlendTime)
	{
		mAnimator.Update(0.5f);
		mAnimator.PlayAnimation(1);
		mAnimator.Update(0.0f);
		EXPECT_NEAR(GetArm(), 15.0f, 0.001f); // it keeps the time
		mAnimator.PlayAnimation(2, 0.0f);
		mAnimator.Update(0.0f);
		EXPECT_FALSE(mAnimator.IsBlending());
		EXPECT_NEAR(GetArm(), 100.0f, 0.001f);
	}

	TEST_F(AnimatorTest, BlendsBothAnimationsWhileTheyMove)
	{
		mAnimator.PlayAnimation(1);
		mAnimator.Update(0.2f);
		mAnimator.PlayAnimation(2, 0.4f);
		mAnimator.Update(0.0f);
		EXPECT_TRUE(mAnimator.IsBlending());
		EXPECT_NEAR(GetArm(), 12.0f, 0.001f); // no jump at the start

		mAnimator.Update(0.2f);
		EXPECT_NEAR(GetArm(), 0.5f * (14.0f + 100.0f), 0.01f); // the first animation is already at 14

		mAnimator.Update(0.2f);
		EXPECT_FALSE(mAnimator.IsBlending());
		EXPECT_NEAR(GetArm(), 100.0f, 0.001f);
	}

	TEST_F(AnimatorTest, NewAnimationStartsFromItsBeginning)
	{
		mAnimator.Update(0.5f);
		mAnimator.PlayAnimation(1, 0.1f);
		mAnimator.Update(0.2f);
		EXPECT_NEAR(GetArm(), 12.0f, 0.001f);
	}

	TEST_F(AnimatorTest, BlendInTheMiddleOfAnotherDoesNotJump)
	{
		mAnimator.PlayAnimation(2, 1.0f);
		mAnimator.PlayAnimation(1, 1.0f); // before any update
		mAnimator.Update(0.0f);
		EXPECT_NEAR(GetArm(), 0.0f, 0.001f);

		mAnimator.PlayAnimation(2, 1.0f);
		mAnimator.Update(0.5f);
		const float before = GetArm();
		EXPECT_NEAR(before, 50.0f, 0.01f);
		mAnimator.PlayAnimation(0, 1.0f);
		mAnimator.Update(0.0f);
		EXPECT_NEAR(GetArm(), before, 0.001f);
		mAnimator.Update(0.5f);
		EXPECT_NEAR(GetArm(), 0.5f * before, 0.01f);
	}

	TEST_F(AnimatorTest, SameAnimationEveryFrameDoesNotRestart)
	{
		for (int i = 0; i < 4; ++i)
		{
			mAnimator.PlayAnimation(1, 0.2f);
			mAnimator.Update(0.1f);
		}
		EXPECT_FALSE(mAnimator.IsBlending());
		EXPECT_NEAR(GetArm(), 14.0f, 0.001f);
	}

	TEST_F(AnimatorTest, StopHoldsThePose)
	{
		mAnimator.PlayAnimation(1);
		mAnimator.Update(0.2f);
		mAnimator.StopAnimation(true);
		mAnimator.Update(0.5f);
		EXPECT_NEAR(GetArm(), 12.0f, 0.001f);
		mAnimator.SetTime(7.0f);
		mAnimator.Update(0.5f);
		EXPECT_NEAR(GetArm(), 17.0f, 0.001f);
		mAnimator.StopAnimation(false);
		mAnimator.Update(0.1f);
		EXPECT_NEAR(GetArm(), 18.0f, 0.001f);
	}

	TEST_F(AnimatorTest, TimeStaysInsideTheAnimation)
	{
		mAnimator.PlayAnimation(1);
		mAnimator.Update(3.4f); // more than one turn
		EXPECT_NEAR(GetArm(), 14.0f, 0.001f);
		mAnimator.Update(-0.6f); // backwards
		EXPECT_NEAR(GetArm(), 18.0f, 0.001f);
	}

	TEST(PoseTest, DecomposeGivesTheSameMatrix)
	{
		for (const Vector3& scale : { Vector3{ 1.0f, 2.0f, 0.5f }, Vector3{ -1.0f, 1.0f, 3.0f } })
		{
			const Quaternion rotation = Quaternion::RotationAxis({ 1.0f, 2.0f, -0.5f }, 2.5f);
			const Matrix4 expected = Matrix4::Transform({ 4.0f, -5.0f, 6.0f }, rotation, scale);
			const BoneTransform parts = Decompose(expected);
			const Matrix4 actual = Matrix4::Transform(parts.position, parts.rotation, parts.scale);
			for (size_t i = 0; i < expected.v.size(); ++i)
			{
				EXPECT_NEAR(actual.v[i], expected.v[i], 0.0001f) << i;
			}
		}
	}

	// The three dancers have the same character, so one can use the animations of the others
	TEST(PoseTest, RealModelsMatchUpdateAnimationPose)
	{
		const auto folder = std::filesystem::path(OMEGA_EXPECTED_MODEL).parent_path().parent_path();
		ModelData model;
		ASSERT_TRUE(ModelLoader::LoadSkeleton(OMEGA_EXPECTED_MODEL, model.skeleton));
		ASSERT_TRUE(ModelLoader::LoadAnimationSet(OMEGA_EXPECTED_MODEL, model.animationSet));
		ASSERT_TRUE(ModelLoader::AddAnimations(folder / "JumpAttack.model", model));
		ASSERT_TRUE(ModelLoader::AddAnimations(folder / "Samba/SambaDancing.model", model));
		ASSERT_EQ(model.animationSet.clips.size(), 3u);
		EXPECT_FLOAT_EQ(model.animationSet.clips[2]->duration, 323.0f);

		const size_t boneCount = model.skeleton.bones.size();
		std::vector<Matrix4> expected(boneCount);
		std::vector<Matrix4> actual(boneCount);
		Pose pose;
		for (const auto& clip : model.animationSet.clips)
		{
			ASSERT_EQ(clip->boneAnimations.size(), boneCount);
			UpdateAnimationPose(model.skeleton.root, expected, 40.5f, true, *clip);
			SamplePose(model.skeleton, *clip, 40.5f, pose);
			UpdatePose(model.skeleton, pose, actual, true);
			for (size_t bone = 0; bone < boneCount; ++bone)
			{
				for (size_t i = 0; i < 16; ++i)
				{
					ASSERT_NEAR(actual[bone].v[i], expected[bone].v[i], 0.01f) << model.skeleton.bones[bone]->name << " " << i;
				}
			}
		}

		// Another character, with other names
		EXPECT_FALSE(ModelLoader::AddAnimations(folder / "Taunt/Taunt.model", model));
		EXPECT_FALSE(ModelLoader::AddAnimations(folder / "Missing.model", model));
		EXPECT_EQ(model.animationSet.clips.size(), 3u);
	}

	// The clip follows the names of the bones and not their order in the file
	TEST(PoseTest, AddAnimationsMatchesTheNames)
	{
		ModelData model;
		ASSERT_TRUE(ModelLoader::LoadSkeleton(OMEGA_EXPECTED_MODEL, model.skeleton));
		ModelData reversed;
		const size_t boneCount = model.skeleton.bones.size();
		for (size_t i = 0; i < boneCount; ++i)
		{
			auto& bone = reversed.skeleton.bones.emplace_back(std::make_unique<Bone>());
			bone->name = model.skeleton.bones[boneCount - 1 - i]->name;
			bone->index = static_cast<int>(i);
		}
		ASSERT_TRUE(ModelLoader::AddAnimations(OMEGA_EXPECTED_MODEL, model));
		ASSERT_TRUE(ModelLoader::AddAnimations(OMEGA_EXPECTED_MODEL, reversed));
		size_t animated = 0;
		for (size_t i = 0; i < boneCount; ++i)
		{
			const auto& expected = model.animationSet.clips[0]->boneAnimations[i];
			const auto& actual = reversed.animationSet.clips[0]->boneAnimations[boneCount - 1 - i];
			ASSERT_EQ(expected == nullptr, actual == nullptr) << i;
			if (expected == nullptr) continue;
			++animated;
			EXPECT_EQ(Magnitude(expected->GetPositionOptimized(3.0f) - actual->GetPositionOptimized(3.0f)), 0.0f) << i;
		}
		EXPECT_GT(animated, 10u);
	}
}

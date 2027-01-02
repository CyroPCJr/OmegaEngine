#include <OmegaEngine/Inc/Omega.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <vector>

using namespace Omega;
using namespace Omega::Audio;
using namespace Omega::Math;

namespace EngineTest
{
	constexpr float FRAME = 1.0f / 60.0f;
	const std::string ENGINE_SOUND = std::string(OMEGA_ASSETS_DIR) + "/Sounds/Engine.wav";

	// Mixes in memory and compares how loud each side is
	class AudioSourceComponentTest : public ::testing::Test
	{
	protected:
		struct Loudness
		{
			float left = 0.0f;
			float right = 0.0f;
		};

		void SetUp() override
		{
			ASSERT_TRUE(AudioSystem::StaticInitialize(AudioOutput::Memory));
			mCamera = mWorld.AddService<CameraService>();
			mWorld.AddService<AudioService>();
			mWorld.Initialize(10);
		}

		void TearDown() override
		{
			mWorld.Terminate();
			AudioSystem::StaticTerminate();
		}

		GameObjectHandle CreateSource(const Vector3& position, bool playOnStart = true, bool loop = true)
		{
			return mWorld.Create("Source", [&](GameObject& object)
			{
				object.AddComponent<TransformComponent>()->position = position;
				auto* source = object.AddComponent<AudioSourceComponent>();
				source->fileName = ENGINE_SOUND;
				source->playOnStart = playOnStart;
				source->loop = loop;
			});
		}

		Loudness Listen(float deltaTime = FRAME)
		{
			mWorld.Update(deltaTime);
			auto& audio = AudioSystem::Get()->get();
			std::vector<float> samples(AudioSystem::MIX_SAMPLE_RATE / 50u * AudioSystem::MIX_CHANNELS);
			audio.Mix(samples); // enough for the volume to change
			samples.resize(AudioSystem::MIX_SAMPLE_RATE / 5u * AudioSystem::MIX_CHANNELS);
			audio.Mix(samples);

			Loudness loudness;
			for (size_t i = 0; i < samples.size(); i += AudioSystem::MIX_CHANNELS)
			{
				loudness.left = std::max(loudness.left, std::abs(samples[i]));
				loudness.right = std::max(loudness.right, std::abs(samples[i + 1]));
			}
			return loudness;
		}

		GameWorld mWorld;
		CameraService* mCamera = nullptr;
	};

	TEST_F(AudioSourceComponentTest, FollowsTheObjectAndItsParent)
	{
		const GameObjectHandle parent = mWorld.Create("Parent", [](GameObject& object) { object.AddComponent<TransformComponent>(); });
		const GameObjectHandle source = CreateSource({ 2.0f, 0.0f, 0.0f });
		ASSERT_TRUE(source->SetParent(parent));
		Loudness loudness = Listen();
		EXPECT_GT(loudness.right, 0.01f);
		EXPECT_GT(loudness.right, loudness.left * 3.0f);

		source->GetComponent<TransformComponent>()->position = { -2.0f, 0.0f, 0.0f };
		loudness = Listen();
		EXPECT_GT(loudness.left, loudness.right * 3.0f);

		parent->GetComponent<TransformComponent>()->position = { 4.0f, 0.0f, 0.0f };
		loudness = Listen();
		EXPECT_GT(loudness.right, loudness.left * 3.0f);

		parent->GetComponent<TransformComponent>()->position = { 100.0f, 0.0f, 0.0f };
		EXPECT_EQ(Listen().right, 0.0f);
	}

	TEST_F(AudioSourceComponentTest, TheCameraHearsIt)
	{
		CreateSource({ 2.0f, 0.0f, 0.0f });
		mCamera->AddCamera("Other")->SetPosition({ 4.0f, 0.0f, 0.0f });
		Loudness loudness = Listen();
		EXPECT_GT(loudness.right, loudness.left * 3.0f);

		mCamera->GetActiveCamera().SetDirection({ 0.0f, 0.0f, -1.0f });
		loudness = Listen();
		EXPECT_GT(loudness.left, loudness.right * 3.0f);

		mCamera->SetActiveCamera("Other");
		loudness = Listen();
		EXPECT_GT(loudness.left, loudness.right * 3.0f);
	}

	TEST_F(AudioSourceComponentTest, PlaysAndStops)
	{
		const GameObjectHandle object = CreateSource({ 1.0f, 0.0f, 0.0f }, false);
		auto* source = object->GetComponent<AudioSourceComponent>();
		EXPECT_FALSE(source->IsPlaying());
		EXPECT_EQ(Listen().right, 0.0f);

		EXPECT_TRUE(source->Play());
		const VoiceId first = source->GetVoice();
		EXPECT_TRUE(source->Play()); // it replaces the first one
		EXPECT_GT(Listen().right, 0.01f);
		EXPECT_TRUE(source->IsPlaying());
		EXPECT_FALSE(AudioSystem::Get()->get().IsPlaying(first));

		source->Stop();
		EXPECT_FALSE(source->IsPlaying());
		EXPECT_EQ(Listen().right, 0.0f);
	}

	TEST_F(AudioSourceComponentTest, DestroyingTheObjectStopsTheSound)
	{
		const GameObjectHandle object = CreateSource({ 1.0f, 0.0f, 0.0f });
		EXPECT_GT(Listen().right, 0.01f);
		mWorld.Destroy(object);
		EXPECT_NEAR(Listen().right, 0.0f, 0.001f); // the end of its short fade
	}

	TEST_F(AudioSourceComponentTest, TheSpeedChangesThePitch)
	{
		// At 60 units per second, the sound of an object that comes closer ends sooner
		const auto measure = [this](float speed)
		{
			const GameObjectHandle object = CreateSource({ 0.0f, 0.0f, 40.0f }, true, false);
			auto* source = object->GetComponent<AudioSourceComponent>();
			auto& position = object->GetComponent<TransformComponent>()->position;
			std::vector<float> samples(AudioSystem::MIX_SAMPLE_RATE / 60u * AudioSystem::MIX_CHANNELS);
			int frames = 0;
			for (; source->IsPlaying() && frames < 1000; ++frames)
			{
				position.z = position.z > 1.0f ? position.z - (speed * FRAME) : 40.0f; // the jump does not count
				mWorld.Update(FRAME);
				AudioSystem::Get()->get().Mix(samples);
			}
			mWorld.Destroy(object);
			return static_cast<float>(frames);
		};
		const float still = measure(0.0f);
		ASSERT_LT(still, 1000.0f);
		EXPECT_NEAR(measure(60.0f) / still, (343.3f - 60.0f) / 343.3f, 0.05f);
	}

	TEST_F(AudioSourceComponentTest, ReadsTheTemplateAndSurvivesAMissingFile)
	{
		Core::StaticMetaRegister();
		Math::StaticMetaRegister();
		META_REGISTER(TransformComponent);
		META_REGISTER(AudioSourceComponent);

		const auto path = std::filesystem::temp_directory_path() / "OmegaAudioSourceTest.json";
		std::ofstream(path) << R"({ "GameObject": { "Components": { "TransformComponent": {}, "AudioSourceComponent": {
			"FileName": "missing.wav", "PlayOnStart": false, "Volume": 0.5, "Pitch": 2, "Loop": true,
			"MinDistance": 3, "MaxDistance": 30, "Doppler": 0, "FixedPitch": true } } } })";
		const GameObjectHandle object = mWorld.Create(path, "Source");
		std::filesystem::remove(path);
		ASSERT_TRUE(object.IsValid());

		auto* source = object->GetComponent<AudioSourceComponent>();
		EXPECT_EQ(source->fileName, "missing.wav");
		EXPECT_FALSE(source->playOnStart);
		EXPECT_FLOAT_EQ(source->volume, 0.5f);
		EXPECT_FLOAT_EQ(source->pitch, 2.0f);
		EXPECT_TRUE(source->loop);
		EXPECT_FLOAT_EQ(source->minDistance, 3.0f);
		EXPECT_FLOAT_EQ(source->maxDistance, 30.0f);
		EXPECT_FLOAT_EQ(source->doppler, 0.0f);
		EXPECT_TRUE(source->fixedPitch);
		EXPECT_FALSE(source->Play());
		mWorld.Update(FRAME);
	}

	TEST(AudioSourceComponentSilentTest, DoesNothingWithoutTheAudioSystem)
	{
		GameWorld world;
		world.AddService<CameraService>();
		world.AddService<AudioService>();
		world.Initialize(1);
		const GameObjectHandle object = world.Create("Source", [](GameObject& gameObject)
		{
			gameObject.AddComponent<TransformComponent>();
			gameObject.AddComponent<AudioSourceComponent>()->fileName = ENGINE_SOUND;
		});
		world.Update(FRAME);
		EXPECT_FALSE(object->GetComponent<AudioSourceComponent>()->Play());
		EXPECT_FALSE(object->GetComponent<AudioSourceComponent>()->IsPlaying());
		world.Terminate();
	}
}

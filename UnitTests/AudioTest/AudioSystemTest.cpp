#include <Audio/Inc/Audio.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace Omega::Audio;
using Omega::Math::Vector3;

namespace AudioTest
{
	constexpr float LEVEL = 0.5f;
	constexpr float TOLERANCE = 0.002f; // the files have 16 bits
	constexpr float SMOOTH_TIME = 0.05f; // longer than a change of volume takes

	struct Level
	{
		float left = 0.0f;
		float right = 0.0f;
	};

	// Mixes in memory, so the tests need neither a device nor to wait for the sounds
	class AudioSystemTest : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
			mFolder = std::filesystem::temp_directory_path() / ("OmegaAudioTest" + std::string(info->name()));
			std::filesystem::create_directories(mFolder);
			ASSERT_TRUE(mAudio.Initialize(AudioOutput::Memory));
		}

		void TearDown() override
		{
			mAudio.Terminate();
			std::filesystem::remove_all(mFolder);
		}

		// Writes a file with the same value in all the samples. It lets the tests read the volume
		// from any sample.
		std::filesystem::path WriteFile(const std::string& name, float seconds, float level = LEVEL)
		{
			const auto path = mFolder / name;
			const auto count = static_cast<uint32_t>(seconds * AudioSystem::MIX_SAMPLE_RATE);
			std::ofstream file(path, std::ios::binary);
			const auto write = [&file](auto value) { file.write(reinterpret_cast<const char*>(&value), sizeof(value)); };
			file << "RIFF";
			write(uint32_t{ 36u + count * 2u });
			file << "WAVEfmt ";
			write(uint32_t{ 16u });
			write(uint16_t{ 1u }); // PCM
			write(uint16_t{ 1u }); // mono
			write(AudioSystem::MIX_SAMPLE_RATE);
			write(AudioSystem::MIX_SAMPLE_RATE * 2u);
			write(uint16_t{ 2u });
			write(uint16_t{ 16u });
			file << "data";
			write(uint32_t{ count * 2u });
			for (uint32_t i = 0; i < count; ++i)
			{
				write(static_cast<int16_t>(level * 32767.0f));
			}
			return path;
		}

		// Advances the time and returns the last sample
		Level Mix(float seconds)
		{
			const auto frames = static_cast<size_t>(std::lround(seconds * AudioSystem::MIX_SAMPLE_RATE));
			mSamples.assign(frames * AudioSystem::MIX_CHANNELS, 0.0f);
			mAudio.Mix(mSamples);
			return { mSamples[mSamples.size() - 2], mSamples.back() };
		}

		void ExpectLevel(const Level& level, float expected, float tolerance = TOLERANCE)
		{
			EXPECT_NEAR(level.left, expected, tolerance);
			EXPECT_NEAR(level.right, expected, tolerance);
		}

		AudioSystem mAudio;
		std::filesystem::path mFolder;
		std::vector<float> mSamples;
	};

	TEST_F(AudioSystemTest, IsSilentWithoutSounds)
	{
		ExpectLevel(Mix(0.1f), 0.0f, 0.0f);
		EXPECT_FALSE(mAudio.HasDevice());
	}

	TEST_F(AudioSystemTest, PlaysASoundUntilItsEnd)
	{
		const VoiceId voice = mAudio.Play(mAudio.LoadSound(WriteFile("a.wav", 0.5f)));
		ASSERT_TRUE(voice.IsValid());
		EXPECT_TRUE(mAudio.IsPlaying(voice));
		ExpectLevel(Mix(0.4f), LEVEL);
		EXPECT_TRUE(mAudio.IsPlaying(voice));
		ExpectLevel(Mix(0.2f), 0.0f);
		EXPECT_FALSE(mAudio.IsPlaying(voice));
	}

	TEST_F(AudioSystemTest, StartsWithTheRequestedVolume)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 0.5f));
		mAudio.Play(sound, { .volume = 0.5f });
		Mix(0.01f);
		EXPECT_NEAR(*std::ranges::max_element(mSamples), LEVEL * 0.5f, TOLERANCE);
	}

	TEST_F(AudioSystemTest, LoadsTheSameFileOnce)
	{
		const auto path = WriteFile("a.wav", 0.1f);
		const SoundId sound = mAudio.LoadSound(path);
		EXPECT_NE(sound, INVALID_SOUND);
		EXPECT_EQ(mAudio.LoadSound(path), sound);
		EXPECT_NE(mAudio.LoadSound(WriteFile("b.wav", 0.1f)), sound);
	}

	TEST_F(AudioSystemTest, RefusesFilesThatItCannotRead)
	{
		std::ofstream(mFolder / "text.wav") << "This is not a sound";
		EXPECT_EQ(mAudio.LoadSound(mFolder / "missing.wav"), INVALID_SOUND);
		EXPECT_EQ(mAudio.LoadSound(mFolder / "text.wav"), INVALID_SOUND);
		EXPECT_FALSE(mAudio.Play(INVALID_SOUND).IsValid());

		// The music that was playing goes on
		ASSERT_TRUE(mAudio.PlayMusic(WriteFile("music.wav", 0.5f)));
		EXPECT_FALSE(mAudio.PlayMusic(mFolder / "missing.wav"));
		EXPECT_TRUE(mAudio.IsMusicPlaying());
	}

	TEST_F(AudioSystemTest, LoadsNamesWithAccents)
	{
		const auto path = mFolder / u8"canção.wav";
		std::filesystem::rename(WriteFile("a.wav", 0.5f), path);
		EXPECT_TRUE(mAudio.Play(mAudio.LoadSound(path)).IsValid());
		EXPECT_TRUE(mAudio.PlayMusic(path));
		ExpectLevel(Mix(0.1f), LEVEL * 2.0f);
	}

	TEST_F(AudioSystemTest, PansToOneSide)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 1.0f));
		const VoiceId voice = mAudio.Play(sound, { .pan = -1.0f });
		Level level = Mix(0.1f);
		EXPECT_NEAR(level.left, LEVEL, TOLERANCE);
		EXPECT_NEAR(level.right, 0.0f, TOLERANCE);

		mAudio.SetPan(voice, 1.0f);
		level = Mix(0.1f);
		EXPECT_NEAR(level.left, 0.0f, TOLERANCE);
		EXPECT_NEAR(level.right, LEVEL, TOLERANCE);
	}

	TEST_F(AudioSystemTest, PlaysOnTheSideOfThePosition)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 5.0f));
		const VoiceId voice = mAudio.Play3D(sound, { .position = { 1.0f, 0.0f, 0.0f } });
		Level level = Mix(0.1f);
		EXPECT_NEAR(level.right, LEVEL, TOLERANCE);
		EXPECT_LT(level.left, LEVEL * 0.25f);

		mAudio.SetPosition(voice, { -1.0f, 0.0f, 0.0f });
		level = Mix(0.1f);
		EXPECT_NEAR(level.left, LEVEL, TOLERANCE);
		EXPECT_LT(level.right, LEVEL * 0.25f);

		mAudio.SetPosition(voice, { 0.0f, 0.0f, 1.0f });
		ExpectLevel(Mix(0.1f), LEVEL * 0.5f);
	}

	TEST_F(AudioSystemTest, TheSidesFollowTheListener)
	{
		// The camera of the engine looks to +Z, with +X on its right
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 5.0f));
		mAudio.Play3D(sound, { .position = { 10.0f, 0.0f, 11.0f } });
		mAudio.SetListener({ .position = { 10.0f, 0.0f, 10.0f }, .direction = { 1.0f, 0.0f, 0.0f } });
		Level level = Mix(0.1f);
		EXPECT_NEAR(level.left, LEVEL, TOLERANCE);
		EXPECT_LT(level.right, LEVEL * 0.25f);

		mAudio.SetListener({ .position = { 10.0f, 0.0f, 10.0f }, .direction = { -1.0f, 0.0f, 0.0f } });
		level = Mix(0.1f);
		EXPECT_NEAR(level.right, LEVEL, TOLERANCE);
		EXPECT_LT(level.left, LEVEL * 0.25f);

		mAudio.SetListener({ .position = { 10.0f, 0.0f, 10.0f }, .direction = { -1.0f, 0.0f, 0.0f }, .up = { 0.0f, -1.0f, 0.0f } });
		level = Mix(0.1f);
		EXPECT_NEAR(level.left, LEVEL, TOLERANCE);
	}

	TEST_F(AudioSystemTest, GetsQuieterWithTheDistance)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 5.0f));
		const VoiceId voice = mAudio.Play3D(sound, { .position = { 1.0f, 0.0f, 0.0f }, .minDistance = 2.0f, .maxDistance = 12.0f });
		EXPECT_NEAR(Mix(0.1f).right, LEVEL, TOLERANCE);
		mAudio.SetPosition(voice, { 7.0f, 0.0f, 0.0f });
		EXPECT_NEAR(Mix(0.1f).right, LEVEL * 0.5f, TOLERANCE);
		mAudio.SetPosition(voice, { 12.0f, 0.0f, 0.0f });
		ExpectLevel(Mix(0.1f), 0.0f);
		mAudio.SetPosition(voice, {}); // in the same place as the listener, without a side
		ExpectLevel(Mix(0.1f), LEVEL);
	}

	TEST_F(AudioSystemTest, MovesWithoutAJumpInTheVolume)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 0.5f));
		const VoiceId voice = mAudio.Play3D(sound, { .position = { 1.0f, 0.0f, 0.0f } }, { .loop = true });
		Mix(0.1f);
		for (const float x : { -1.0f, 100.0f, 1.0f }) // the other side, out of reach and back
		{
			Level last{ mSamples[mSamples.size() - 2], mSamples.back() };
			mAudio.SetPosition(voice, { x, 0.0f, 0.0f });
			Mix(0.3f);
			for (size_t i = 0; i < mSamples.size(); i += AudioSystem::MIX_CHANNELS)
			{
				ASSERT_NEAR(mSamples[i], last.left, 0.01f);
				ASSERT_NEAR(mSamples[i + 1], last.right, 0.01f);
				last = { mSamples[i], mSamples[i + 1] };
			}
		}
		EXPECT_NEAR(mSamples.back(), LEVEL, TOLERANCE);
	}

	TEST_F(AudioSystemTest, ALoopOutOfReachWaitsAndComesBack)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 0.5f));
		const VoiceId voice = mAudio.Play3D(sound, { .position = { 100.0f, 0.0f, 0.0f } }, { .loop = true });
		ExpectLevel(Mix(1.0f), 0.0f);
		EXPECT_TRUE(mAudio.IsPlaying(voice));

		// The sound or the listener can come closer
		mAudio.SetListener({ .position = { 99.0f, 0.0f, 0.0f } });
		EXPECT_NEAR(Mix(0.1f).right, LEVEL, TOLERANCE);
		mAudio.SetListener({});
		ExpectLevel(Mix(1.0f), 0.0f);
		mAudio.SetPosition(voice, { 1.0f, 0.0f, 0.0f });
		EXPECT_NEAR(Mix(1.0f).right, LEVEL, TOLERANCE);

		// A stopped sound does not come back
		mAudio.SetPosition(voice, { 100.0f, 0.0f, 0.0f });
		Mix(1.0f);
		mAudio.Stop(voice, 1.0f);
		EXPECT_FALSE(mAudio.IsPlaying(voice));
		mAudio.SetListener({ .position = { 99.0f, 0.0f, 0.0f } });
		ExpectLevel(Mix(0.1f), 0.0f);
	}

	TEST_F(AudioSystemTest, AFadeThatGoesOutOfReachStillEnds)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 0.5f));
		const VoiceId voice = mAudio.Play3D(sound, { .position = { 1.0f, 0.0f, 0.0f } }, { .loop = true });
		Mix(0.1f);
		mAudio.Stop(voice, 0.5f);
		mAudio.SetPosition(voice, { 100.0f, 0.0f, 0.0f });
		Mix(0.1f);
		mAudio.SetPosition(voice, { 1.0f, 0.0f, 0.0f });
		Mix(0.5f);
		EXPECT_FALSE(mAudio.IsPlaying(voice));
		ExpectLevel(Mix(0.1f), 0.0f);
	}

	TEST_F(AudioSystemTest, ASoundOutOfReachWithoutLoopEndsInTime)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 0.5f));
		const VoiceId voice = mAudio.Play3D(sound, { .position = { 100.0f, 0.0f, 0.0f } });
		Mix(0.4f);
		EXPECT_TRUE(mAudio.IsPlaying(voice));
		Mix(0.2f);
		EXPECT_FALSE(mAudio.IsPlaying(voice));
	}

	TEST_F(AudioSystemTest, DopplerChangesThePitch)
	{
		// At the limit of speed, a sound that comes closer plays twice as fast
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 1.0f));
		const Vector3 position{ 1.0f, 0.0f, 0.0f };
		const Vector3 closer{ -1000.0f, 0.0f, 0.0f };
		const VoiceId fast = mAudio.Play3D(sound, { .position = position, .velocity = closer });
		const VoiceId normal = mAudio.Play3D(sound, { .position = position, .velocity = closer, .doppler = 0.0f });
		const VoiceId fixed = mAudio.Play3D(sound, { .position = position, .velocity = closer }, { .fixedPitch = true });
		const VoiceId strong = mAudio.Play3D(sound, { .position = position, .velocity = closer, .doppler = 4.0f });
		const VoiceId away = mAudio.Play3D(sound, { .position = position, .velocity = -closer });
		Mix(0.4f);
		EXPECT_TRUE(mAudio.IsPlaying(strong)); // the same limit
		Mix(0.2f);
		EXPECT_FALSE(mAudio.IsPlaying(strong));
		EXPECT_FALSE(mAudio.IsPlaying(fast));
		EXPECT_TRUE(mAudio.IsPlaying(normal));
		EXPECT_TRUE(mAudio.IsPlaying(fixed));
		Mix(0.5f);
		EXPECT_FALSE(mAudio.IsPlaying(normal));
		EXPECT_FALSE(mAudio.IsPlaying(fixed));
		EXPECT_TRUE(mAudio.IsPlaying(away));
	}

	TEST_F(AudioSystemTest, FixedPitchSoundsTheSame)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 0.5f));
		const VoiceId voice = mAudio.Play(sound, { .volume = 0.5f, .fixedPitch = true });
		ExpectLevel(Mix(0.4f), LEVEL * 0.5f);
		Mix(0.2f);
		EXPECT_FALSE(mAudio.IsPlaying(voice));
	}

	TEST_F(AudioSystemTest, PositionDoesNothingToASoundWithoutOne)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 0.5f));
		mAudio.SetPosition(mAudio.Play(sound, { .loop = true }), { 100.0f, 0.0f, 0.0f });
		ExpectLevel(Mix(0.3f), LEVEL);
	}

	TEST_F(AudioSystemTest, PitchChangesTheDuration)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 0.4f));
		const VoiceId fast = mAudio.Play(sound, { .pitch = 2.0f });
		const VoiceId slow = mAudio.Play(sound, { .pitch = 0.5f });
		Mix(0.25f);
		EXPECT_FALSE(mAudio.IsPlaying(fast));
		Mix(0.4f);
		EXPECT_TRUE(mAudio.IsPlaying(slow));
	}

	TEST_F(AudioSystemTest, LoopsUntilItIsStopped)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 0.1f));
		const VoiceId voice = mAudio.Play(sound, { .loop = true });
		ExpectLevel(Mix(1.05f), LEVEL);
		EXPECT_TRUE(mAudio.IsPlaying(voice));
		mAudio.Stop(voice);
		EXPECT_FALSE(mAudio.IsPlaying(voice));
		ExpectLevel(Mix(0.1f), 0.0f);
	}

	TEST_F(AudioSystemTest, FadesOutBeforeStopping)
	{
		const VoiceId voice = mAudio.Play(mAudio.LoadSound(WriteFile("a.wav", 2.0f)));
		Mix(0.1f);
		mAudio.Stop(voice, 1.0f);
		ExpectLevel(Mix(0.5f), LEVEL * 0.5f, 0.02f);
		EXPECT_TRUE(mAudio.IsPlaying(voice));
		ExpectLevel(Mix(0.6f), 0.0f);
		EXPECT_FALSE(mAudio.IsPlaying(voice));
	}

	TEST_F(AudioSystemTest, OldVoiceDoesNotChangeTheNewSound)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 1.0f));
		const VoiceId first = mAudio.Play(sound);
		mAudio.Stop(first);
		const VoiceId second = mAudio.Play(sound);
		ASSERT_EQ(first.index, second.index);

		mAudio.SetVolume(first, 0.0f);
		mAudio.Stop(first);
		EXPECT_FALSE(mAudio.IsPlaying(first));
		EXPECT_TRUE(mAudio.IsPlaying(second));
		ExpectLevel(Mix(0.1f), LEVEL);
	}

	TEST_F(AudioSystemTest, RefusesASoundWhenAllTheVoicesPlay)
	{
		const SoundId sound = mAudio.LoadSound(WriteFile("a.wav", 0.1f));
		for (uint32_t i = 0; i < AudioSystem::MAX_VOICES; ++i)
		{
			ASSERT_TRUE(mAudio.Play(sound, { .volume = 0.0f }).IsValid());
		}
		EXPECT_FALSE(mAudio.Play(sound).IsValid());
		Mix(0.2f);
		EXPECT_TRUE(mAudio.Play(sound).IsValid());
	}

	TEST_F(AudioSystemTest, VolumesMultiply)
	{
		mAudio.Play(mAudio.LoadSound(WriteFile("a.wav", 5.0f)));
		mAudio.SetSoundVolume(0.5f);
		ExpectLevel(Mix(SMOOTH_TIME), LEVEL * 0.5f);
		mAudio.SetMasterVolume(0.5f);
		ExpectLevel(Mix(SMOOTH_TIME), LEVEL * 0.25f);
		mAudio.SetMusicVolume(0.0f); // does not change the sounds
		ExpectLevel(Mix(SMOOTH_TIME), LEVEL * 0.25f);

		mAudio.SetSoundVolume(2.0f);
		mAudio.SetMasterVolume(-1.0f);
		EXPECT_EQ(mAudio.GetSoundVolume(), 1.0f);
		EXPECT_EQ(mAudio.GetMasterVolume(), 0.0f);
		EXPECT_EQ(mAudio.GetMusicVolume(), 0.0f);
	}

	TEST_F(AudioSystemTest, ChangesTheVolumeWithoutAJump)
	{
		const VoiceId voice = mAudio.Play(mAudio.LoadSound(WriteFile("a.wav", 1.0f)));
		Mix(0.1f);
		mAudio.SetVolume(voice, 0.0f);
		ExpectLevel(Mix(SMOOTH_TIME), 0.0f);
		for (size_t i = AudioSystem::MIX_CHANNELS; i < mSamples.size(); ++i)
		{
			ASSERT_NEAR(mSamples[i], mSamples[i - AudioSystem::MIX_CHANNELS], 0.01f);
		}
	}

	TEST_F(AudioSystemTest, PausesTheSoundsButNotTheMusic)
	{
		const VoiceId voice = mAudio.Play(mAudio.LoadSound(WriteFile("a.wav", 0.5f)));
		ASSERT_TRUE(mAudio.PlayMusic(WriteFile("music.wav", 0.5f, 0.25f)));
		ExpectLevel(Mix(0.3f), LEVEL + 0.25f);

		mAudio.PauseSounds();
		ExpectLevel(Mix(1.0f), 0.25f);
		EXPECT_TRUE(mAudio.IsPlaying(voice));

		mAudio.ResumeSounds();
		ExpectLevel(Mix(0.1f), LEVEL + 0.25f);
		Mix(0.2f);
		EXPECT_FALSE(mAudio.IsPlaying(voice));
	}

	TEST_F(AudioSystemTest, UnloadStopsTheSounds)
	{
		const auto path = WriteFile("a.wav", 1.0f);
		const SoundId sound = mAudio.LoadSound(path);
		const VoiceId voice = mAudio.Play(sound);
		mAudio.UnloadSounds();
		EXPECT_FALSE(mAudio.IsPlaying(voice));
		EXPECT_FALSE(mAudio.Play(sound).IsValid());
		ExpectLevel(Mix(0.1f), 0.0f);
		EXPECT_NE(mAudio.LoadSound(path), sound);
	}

	TEST_F(AudioSystemTest, MusicLoops)
	{
		// Longer than the parts of one second that miniaudio reads from the file
		ASSERT_TRUE(mAudio.PlayMusic(WriteFile("music.wav", 1.3f)));
		Mix(0.01f); // the first samples are still zero
		Mix(5.0f);
		EXPECT_TRUE(mAudio.IsMusicPlaying());
		EXPECT_NEAR(*std::ranges::min_element(mSamples), LEVEL, TOLERANCE); // no silence between the end and the start
	}

	TEST_F(AudioSystemTest, MusicWithoutLoopEndsAndDoesNotResume)
	{
		ASSERT_TRUE(mAudio.PlayMusic(WriteFile("music.wav", 1.3f), { .loop = false }));
		ExpectLevel(Mix(1.2f), LEVEL);
		ExpectLevel(Mix(0.2f), 0.0f);
		EXPECT_FALSE(mAudio.IsMusicPlaying());
		mAudio.ResumeMusic();
		ExpectLevel(Mix(0.1f), 0.0f);
		EXPECT_FALSE(mAudio.IsMusicPlaying());
	}

	TEST_F(AudioSystemTest, MusicPausesAndResumesFromTheSamePlace)
	{
		ASSERT_TRUE(mAudio.PlayMusic(WriteFile("music.wav", 0.5f), { .loop = false }));
		Mix(0.3f);
		mAudio.PauseMusic();
		EXPECT_FALSE(mAudio.IsMusicPlaying());
		ExpectLevel(Mix(1.0f), 0.0f);
		mAudio.ResumeMusic();
		EXPECT_TRUE(mAudio.IsMusicPlaying());
		ExpectLevel(Mix(0.1f), LEVEL);
		ExpectLevel(Mix(0.2f), 0.0f);
	}

	TEST_F(AudioSystemTest, MusicFadesIntoTheNext)
	{
		ASSERT_TRUE(mAudio.PlayMusic(WriteFile("one.wav", 0.5f, 0.5f)));
		Mix(0.5f);
		ASSERT_TRUE(mAudio.PlayMusic(WriteFile("two.wav", 0.5f, -0.5f), { .fadeTime = 1.0f }));
		ExpectLevel(Mix(0.25f), 0.25f, 0.02f);
		ExpectLevel(Mix(0.25f), 0.0f, 0.02f);
		ExpectLevel(Mix(0.6f), -0.5f);

		mAudio.StopMusic();
		EXPECT_FALSE(mAudio.IsMusicPlaying());
		ExpectLevel(Mix(0.1f), 0.0f);
	}

	TEST_F(AudioSystemTest, ReadsOggFiles)
	{
		const std::filesystem::path sounds = std::filesystem::path(OMEGA_ASSETS_DIR) / "Sounds";
		ASSERT_NE(mAudio.LoadSound(sounds / "Coin.wav"), INVALID_SOUND);
		ASSERT_TRUE(mAudio.PlayMusic(sounds / "Calm.ogg"));
		Mix(3.0f);
		EXPECT_GT(*std::ranges::max_element(mSamples), 0.1f);
		EXPECT_LE(*std::ranges::max_element(mSamples), 1.0f);
	}

	// Uses the sound device, or the silent one of miniaudio when there is none
	TEST(AudioSystemDeviceTest, StartsPlaysAndStops)
	{
		EXPECT_FALSE(AudioSystem::Get().has_value());
		ASSERT_TRUE(AudioSystem::StaticInitialize());
		auto& audio = AudioSystem::Get()->get();
		audio.SetMasterVolume(0.0f);
		const std::filesystem::path sounds = std::filesystem::path(OMEGA_ASSETS_DIR) / "Sounds";
		EXPECT_TRUE(audio.Play(audio.LoadSound(sounds / "Coin.wav")).IsValid());
		EXPECT_TRUE(audio.PlayMusic(sounds / "Calm.ogg"));
		AudioSystem::StaticTerminate(); // while they play
		EXPECT_FALSE(AudioSystem::Get().has_value());
	}
}

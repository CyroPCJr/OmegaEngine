#pragma once

#include "AudioTypes.h"

#include <span>

namespace Omega::Audio
{
	// Plays sound effects and one music at a time, from .wav, .ogg, .mp3 and .flac files.
	// Call it from one thread only. The mixing runs on a thread of its own.
	class AudioSystem final
	{
	public:
		static constexpr uint32_t MAX_VOICES = 64u; // sound effects at the same time

		// Format of the samples of Mix()
		static constexpr uint32_t MIX_CHANNELS = 2u;
		static constexpr uint32_t MIX_SAMPLE_RATE = 48000u;

		static bool StaticInitialize(AudioOutput output = AudioOutput::Device);
		static void StaticTerminate();
		static std::optional<std::reference_wrapper<AudioSystem>> Get();

	public:
		AudioSystem() noexcept;
		~AudioSystem();

		AudioSystem(const AudioSystem&) = delete;
		AudioSystem& operator=(const AudioSystem&) = delete;

		bool Initialize(AudioOutput output = AudioOutput::Device);
		void Terminate();

		// False when the computer has no sound device
		bool HasDevice() const;

		// Sound effects. The whole file stays in memory, so prefer PlayMusic() for long ones.

		// Loads each file only once. Returns INVALID_SOUND when it cannot be read.
		SoundId LoadSound(const std::filesystem::path& path);
		// Stops all the sound effects and forgets their files. The music goes on.
		void UnloadSounds();

		// Returns an invalid voice when MAX_VOICES are already playing
		VoiceId Play(SoundId sound, const SoundParams& params = {});
		// The volume of the sound and of each side follow its position and the listener
		VoiceId Play3D(SoundId sound, const SpatialParams& spatial, const SoundParams& params = {});
		void Stop(VoiceId voice, float fadeTime = 0.0f);
		void StopSounds();
		bool IsPlaying(VoiceId voice) const; // also true while the sounds are paused

		// They do nothing when the sound has already ended
		void SetVolume(VoiceId voice, float volume);
		void SetPitch(VoiceId voice, float pitch);
		void SetPan(VoiceId voice, float pan);
		void SetPosition(VoiceId voice, const Math::Vector3& position, const Math::Vector3& velocity = {}); // only for Play3D()

		// For the sounds in 3D
		void SetListener(const Listener& listener);

		// A sound that starts during the pause waits for ResumeSounds()
		void PauseSounds();
		void ResumeSounds();

		// Music. The file is read while it plays.

		// Returns false when the file cannot be read, and then the current music goes on
		bool PlayMusic(const std::filesystem::path& path, const MusicParams& params = {});
		void StopMusic(float fadeTime = 0.0f);
		void PauseMusic();
		void ResumeMusic();
		bool IsMusicPlaying() const; // false while it is paused or fading out

		// Volumes from 0 to 1
		void SetMasterVolume(float volume);
		void SetSoundVolume(float volume);
		void SetMusicVolume(float volume);
		float GetMasterVolume() const;
		float GetSoundVolume() const;
		float GetMusicVolume() const;

		// Only for AudioOutput::Memory: writes the next samples, left and right in turns
		void Mix(std::span<float> samples);

	private:
		struct Mixer; // hides miniaudio from the users of this header

		VoiceId PlayVoice(SoundId sound, const SoundParams& params, const SpatialParams* spatial);

		std::unique_ptr<Mixer> mMixer;
	};
}

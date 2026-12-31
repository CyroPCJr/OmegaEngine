#pragma once

namespace Omega::Audio
{
	enum class AudioOutput
	{
		Device, // the speakers. Without any, the sounds play in silence
		Memory, // no device: the caller takes the samples with AudioSystem::Mix()
	};

	using SoundId = uint32_t;
	inline constexpr SoundId INVALID_SOUND = 0u;

	// One sound that is playing. It stays safe to use after the sound ends.
	struct VoiceId
	{
		uint32_t index = 0u;
		uint32_t generation = 0u; // zero when the sound could not play

		constexpr bool IsValid() const noexcept { return generation != 0u; }
		constexpr bool operator==(const VoiceId&) const noexcept = default;
	};

	struct SoundParams
	{
		float volume = 1.0f;
		float pitch = 1.0f; // 2 is one octave higher and twice as fast
		float pan = 0.0f; // from -1 (left) to 1 (right)
		bool loop = false;
	};

	struct MusicParams
	{
		float volume = 1.0f;
		float fadeTime = 0.0f; // in seconds. The previous music fades out in the same time
		bool loop = true;
	};
}

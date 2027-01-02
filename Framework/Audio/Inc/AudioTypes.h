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
		bool fixedPitch = false; // about 3 times faster to mix. Turns off SetPitch() and the Doppler effect.
	};

	// Where a sound in 3D comes from, in the same space as the camera. Files with one channel work best, because
	// the two channels of a stereo file stay apart.
	// A sound straight ahead or behind plays at half of its volume in each side, and one beside the listener
	// plays at its whole volume on that side.
	struct SpatialParams
	{
		Math::Vector3 position = {};
		Math::Vector3 velocity = {}; // in units per second, only for the Doppler effect
		float minDistance = 1.0f; // closer than this, it does not get louder
		float maxDistance = 50.0f; // from here on, it is silent
		float doppler = 1.0f; // zero turns the effect off. The speed of sound is 343.3 units per second.
	};

	// The ears of the player
	struct Listener
	{
		Math::Vector3 position = {};
		Math::Vector3 direction = { 0.0f, 0.0f, 1.0f };
		Math::Vector3 up = { 0.0f, 1.0f, 0.0f };
		Math::Vector3 velocity = {}; // in units per second, only for the Doppler effect
	};

	struct MusicParams
	{
		float volume = 1.0f;
		float fadeTime = 0.0f; // in seconds. The previous music fades out in the same time
		bool loop = true;
	};
}

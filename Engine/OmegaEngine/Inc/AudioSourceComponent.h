#pragma once

#include "Component.h"

namespace Omega
{
	class AudioService;
	class TransformComponent;

	// Plays a sound where the object is. The object needs a TransformComponent, and the world needs an AudioService
	// and a CameraService. Destroying the object stops its sound. For a sound that has to go on after that, such as
	// an explosion, use AudioSystem::Play3D.
	class AudioSourceComponent final : public Component
	{
	public:
		META_DERIVED_DECLARE

		void Initialize() override;
		void Terminate() override;

		// From the start, also when it is already playing. Returns false when it cannot play.
		bool Play();
		void Stop(float fadeTime = 0.0f);
		bool IsPlaying() const;

		// To change the sound that is playing, with AudioSystem::SetVolume and SetPitch
		Audio::VoiceId GetVoice() const noexcept { return mVoice; }

		std::string fileName; // Set it before the object is initialized
		bool playOnStart = true;

		// They change at the next Play()
		float volume = 1.0f;
		float pitch = 1.0f;
		bool loop = false;
		float minDistance = 1.0f; // closer than this, the sound does not get louder
		float maxDistance = 50.0f; // from here on, the sound is silent
		float doppler = 1.0f; // how much the speed of the object and of the camera changes the pitch
		bool fixedPitch = false; // about 3 times faster to mix. Turns off the Doppler effect and AudioSystem::SetPitch.

	private:
		friend class AudioService;
		void UpdatePosition(float deltaTime);

		AudioService* mAudioService = nullptr;
		const TransformComponent* mTransformComponent = nullptr;
		Audio::SoundId mSound = Audio::INVALID_SOUND;
		Audio::VoiceId mVoice;
		Math::Vector3 mLastPosition;
	};
}

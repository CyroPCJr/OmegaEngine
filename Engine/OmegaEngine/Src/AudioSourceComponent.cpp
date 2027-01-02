#include "Precompiled.h"
#include "AudioSourceComponent.h"

#include "AudioService.h"
#include "GameObject.h"
#include "GameWorld.h"
#include "TransformComponent.h"

using namespace Omega;
using namespace Omega::Audio;
using namespace Omega::Math;

META_DERIVED_BEGIN(AudioSourceComponent, Component)
	META_FIELD_BEGIN
		META_FIELD(fileName, "FileName")
		META_FIELD(playOnStart, "PlayOnStart")
		META_FIELD(volume, "Volume")
		META_FIELD(pitch, "Pitch")
		META_FIELD(loop, "Loop")
		META_FIELD(minDistance, "MinDistance")
		META_FIELD(maxDistance, "MaxDistance")
		META_FIELD(doppler, "Doppler")
		META_FIELD(fixedPitch, "FixedPitch")
	META_FIELD_END
META_CLASS_END

namespace
{
	constexpr float CUT_TIME = 0.02f; // in seconds. A sound that stops at once makes a click.
}

void AudioSourceComponent::Initialize()
{
	mTransformComponent = GetOwner().GetComponent<TransformComponent>();
	mAudioService = GetOwner().GetWorld().GetService<AudioService>();
	OMEGAASSERT(mTransformComponent != nullptr, "[AudioSourceComponent] -- The object needs a TransformComponent.");
	OMEGAASSERT(mAudioService != nullptr, "[AudioSourceComponent] -- The world needs an AudioService.");
	if (mTransformComponent == nullptr || mAudioService == nullptr) return;

	mAudioService->Register(*this);
	if (const auto audio = AudioSystem::Get()) mSound = audio->get().LoadSound(fileName);
	if (playOnStart) Play();
}

void AudioSourceComponent::Terminate()
{
	Stop(CUT_TIME);
	if (mAudioService) mAudioService->Unregister(*this);
	mAudioService = nullptr;
	mTransformComponent = nullptr;
}

bool AudioSourceComponent::Play()
{
	const auto audio = AudioSystem::Get();
	if (!audio || mTransformComponent == nullptr) return false;

	Stop(CUT_TIME);
	mLastPosition = mTransformComponent->GetWorldPosition();
	const SpatialParams spatial{ .position = mLastPosition, .minDistance = minDistance, .maxDistance = maxDistance, .doppler = doppler };
	const SoundParams params{ .volume = volume, .pitch = pitch, .loop = loop, .fixedPitch = fixedPitch };
	mVoice = audio->get().Play3D(mSound, spatial, params);
	return mVoice.IsValid();
}

void AudioSourceComponent::Stop(float fadeTime)
{
	if (const auto audio = AudioSystem::Get()) audio->get().Stop(mVoice, fadeTime);
}

bool AudioSourceComponent::IsPlaying() const
{
	const auto audio = AudioSystem::Get();
	return audio && audio->get().IsPlaying(mVoice);
}

void AudioSourceComponent::UpdatePosition(float deltaTime)
{
	if (!IsPlaying()) return;

	const Vector3 position = mTransformComponent->GetWorldPosition();
	AudioSystem::Get()->get().SetPosition(mVoice, position, AudioService::GetVelocity(mLastPosition, position, deltaTime));
	mLastPosition = position;
}

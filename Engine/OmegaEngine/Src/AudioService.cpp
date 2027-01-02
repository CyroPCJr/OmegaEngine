#include "Precompiled.h"
#include "AudioService.h"

#include "AudioSourceComponent.h"
#include "CameraService.h"
#include "GameWorld.h"

using namespace Omega;
using namespace Omega::Audio;
using namespace Omega::Math;

META_DERIVED_BEGIN(AudioService, Service)
	META_NO_FIELD
META_CLASS_END

void AudioService::Terminate()
{
	OMEGAASSERT(mComponents.empty(), "[AudioService] -- There are still objects with sounds.");
	mLastPosition.reset();
}

void AudioService::Update(float deltaTime)
{
	if (!AudioSystem::Get()) return;

	UpdateListener(deltaTime);
	for (AudioSourceComponent* component : mComponents)
	{
		component->UpdatePosition(deltaTime);
	}
}

void AudioService::UpdateListener(float deltaTime)
{
	const auto* cameraService = GetWorld().GetService<CameraService>();
	OMEGAASSERT(cameraService != nullptr, "[AudioService] -- The world needs a CameraService.");
	if (cameraService == nullptr) return;

	const Graphics::Camera& camera = cameraService->GetActiveCamera();
	const Vector3& position = camera.GetPosition();
	AudioSystem::Get()->get().SetListener({
		.position = position,
		.direction = camera.GetDirection(),
		.velocity = GetVelocity(mLastPosition.value_or(position), position, deltaTime),
	});
	mLastPosition = position;
}

Vector3 AudioService::GetVelocity(const Vector3& lastPosition, const Vector3& position, float deltaTime)
{
	constexpr float JUMP_SPEED = 150.0f; // in units per second
	const Vector3 distance = position - lastPosition;
	const float limit = JUMP_SPEED * deltaTime;
	return deltaTime > 0.0f && MagnitudeSqr(distance) <= limit * limit ? distance / deltaTime : Vector3{};
}

void AudioService::Register(AudioSourceComponent& component)
{
	mComponents.push_back(&component);
}

void AudioService::Unregister(const AudioSourceComponent& component)
{
	std::erase(mComponents, &component);
}

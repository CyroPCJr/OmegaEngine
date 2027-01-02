#include "DancerComponent.h"

using namespace NightDance;
using namespace Omega;
using namespace Omega::Math;

namespace
{
	constexpr int DANCE_CLIP = 1; // the first one is for the pose of who sleeps
	constexpr float BLEND_TIME = 0.6f; // in seconds
	constexpr float FADE_TIME = 0.8f;
	constexpr float BEATS_PER_SECOND = 2.0f;
	// More than one, because the clothes in the texture are almost black
	constexpr Graphics::Color ASLEEP_COLOR{ 0.8f, 0.8f, 1.0f, 1.0f };
	constexpr Graphics::Color AWAKE_COLOR{ 3.0f, 3.0f, 3.0f, 1.0f };
}

META_DERIVED_BEGIN(DancerComponent, Component)
	META_NO_FIELD
META_CLASS_END

void DancerComponent::Initialize()
{
	mAnimator = GetOwner().GetComponent<AnimatorComponent>();
	mAnimator->speed = 0.0f;
	mModel = GetOwner().GetComponent<ModelComponent>();
	mModel->material.diffuse = ASLEEP_COLOR;
}

void DancerComponent::Update(float deltaTime)
{
	if (!mAwake) return;

	mTime += deltaTime;
	const float fade = std::min(mTime / FADE_TIME, 1.0f);
	mModel->material.diffuse = ASLEEP_COLOR + ((AWAKE_COLOR - ASLEEP_COLOR) * fade);

	const float beat = 0.75f + (0.25f * std::cos(mTime * BEATS_PER_SECOND * Constants::TwoPi));
	light->GetComponent<PointLightComponent>()->diffuse = color * (1.6f * beat * fade);
}

void DancerComponent::WakeUp()
{
	if (mAwake) return;

	mAwake = true;
	mAnimator->speed = danceSpeed;
	mAnimator->Play(DANCE_CLIP, BLEND_TIME);
	light->GetComponent<PointLightComponent>()->enabled = true;
	GetOwner().GetComponent<AudioSourceComponent>()->Play();
}

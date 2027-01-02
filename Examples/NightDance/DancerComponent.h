#pragma once

#include <OmegaEngine/Inc/Omega.h>

namespace NightDance
{
	// A dancer that stands still in the dark until the ball arrives. It needs a ModelComponent and an AnimatorComponent.
	class DancerComponent final : public Omega::Component
	{
	public:
		META_DERIVED_DECLARE

		void Initialize() override;
		void Update(float deltaTime) override;

		void WakeUp();
		bool IsAwake() const noexcept { return mAwake; }

		// Set these before the object is initialized
		Omega::GameObjectHandle light; // with a PointLightComponent
		Omega::Graphics::Color color = Omega::Graphics::Colors::White;
		float danceSpeed = 1.0f;

	private:
		Omega::AnimatorComponent* mAnimator = nullptr;
		Omega::ModelComponent* mModel = nullptr;
		float mTime = 0.0f; // since it woke up
		bool mAwake = false;
	};
}

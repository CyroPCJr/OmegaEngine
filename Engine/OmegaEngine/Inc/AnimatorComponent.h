#pragma once

#include "Component.h"

namespace Omega
{
	// Plays an animation of the model again and again. The object needs a ModelComponent.
	class AnimatorComponent final : public Component
	{
	public:
		META_DERIVED_DECLARE

		void Initialize() override;
		void Terminate() override;

		void Update(float deltaTime) override;

		// Starts the animation from its beginning. Returns false if the model does not have it.
		// With a blendTime, in seconds, the current pose changes to it little by little. Then nothing happens if the
		// animation is already the current one, so it can be called every frame.
		bool Play(int index, float blendTime = 0.0f);

		// The transforms of the bones, ready for the shader. Empty while there is no animation.
		std::span<const Math::Matrix4> GetPose() const noexcept;

		int clip = 0; // the animation that plays when the object is initialized
		float speed = 1.0f; // zero stops the animation where it is

	private:
		Graphics::Animator mAnimator;
		const Graphics::Model* mModel = nullptr;
		bool mPlaying = false;
	};
}

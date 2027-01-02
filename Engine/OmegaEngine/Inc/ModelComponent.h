#pragma once

#include "Component.h"

namespace Omega
{
	class AnimatorComponent;
	class RenderService;
	class TransformComponent;

	// Shows a model where the object is. The object needs a TransformComponent, and the world needs a RenderService
	// and a CameraService. Without an AnimatorComponent, the model stays in its bind pose.
	class ModelComponent final : public Component
	{
	public:
		META_DERIVED_DECLARE

		void Initialize() override;
		void Terminate() override;

		// nullptr before the object is initialized
		const Graphics::Model* GetModel() const noexcept { return mModel; }
		// Ready for the shader. Empty if the model has no bones.
		const std::vector<Math::Matrix4>& GetBindPose() const noexcept { return mBindPose; }

		std::string fileName; // Set it before the object is initialized
		bool castShadow = true;
		Graphics::Material material{ Graphics::Colors::White, Graphics::Colors::White, Graphics::Colors::White, 10.0f };

	private:
		friend class RenderService;

		// The box in the space of the model, in the current pose. Nothing if the model has no vertices.
		std::optional<Math::AABB> GetBox() const;
		// Sends the current pose to the GPU. The bind pose is already there, because it never changes.
		void UpdateBones() const;
		void BindBones() const;

		RenderService* mRenderService = nullptr;
		const TransformComponent* mTransform = nullptr;
		const AnimatorComponent* mAnimator = nullptr; // nullptr if the object has none
		const Graphics::Model* mModel = nullptr;
		std::vector<Math::Matrix4> mBindPose;
		std::optional<Math::AABB> mBindPoseBox;
		Graphics::ConstantBuffer mBoneBuffer; // not initialized if the model has no bones
	};
}

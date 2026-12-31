#pragma once

#include "Component.h"

namespace Omega
{
	class RenderService;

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
		Graphics::Material material{ Graphics::Colors::White, Graphics::Colors::White, Graphics::Colors::White, 10.0f };

	private:
		RenderService* mRenderService = nullptr;
		const Graphics::Model* mModel = nullptr;
		std::vector<Math::Matrix4> mBindPose;
	};
}

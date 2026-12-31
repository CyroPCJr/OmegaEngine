#pragma once

#include "Service.h"

namespace Omega
{
	class ModelComponent;

	// Draws the objects that have a ModelComponent, as the active camera of the CameraService sees them.
	// It skips the ones that are outside of the view.
	class RenderService final : public Service
	{
	public:
		META_DERIVED_DECLARE

		void Initialize() override;
		void Terminate() override;

		void Render() override;

		// The objects with the same file share one model, which stays loaded until the world terminates.
		// If the file cannot be read, the model is empty and draws nothing.
		const Graphics::Model& LoadModel(const std::filesystem::path& fileName);
		// Gives the animations of another file to all the objects with the model, after the ones that it already has.
		// Call it once for each file. Returns false if they do not fit the model.
		bool AddAnimations(const std::filesystem::path& modelFileName, const std::filesystem::path& animationFileName);

		void SetDirectionalLight(const Graphics::DirectionalLight& light) noexcept { mDirectionalLight = light; }
		// The point and spot lights of the world, in world space. They stay until they are changed or cleared.
		Graphics::LocalLights& GetLocalLights() noexcept { return mLocalLights; }

		// How many objects the last Render drew
		size_t GetDrawnCount() const noexcept { return mDrawnCount; }

	private:
		friend class ModelComponent;
		void Register(const ModelComponent& component);
		void Unregister(const ModelComponent& component);

		static constexpr size_t MAX_BONES = 256; // the same as in Standard.fx

		struct TransformData
		{
			Math::Matrix4 world;
			Math::Matrix4 wvp;
			Math::Vector3 viewPosition;
			float padding = 0.0f;
		};

		struct SettingsData
		{
			float specularMapWeight = 0.0f;
			float bumpMapWeight = 0.0f;
			float normalMapWeight = 0.0f;
			float aoMapWeight = 0.0f;
			float brightness = 1.0f;
			int useShadow = 0;
			float depthBias = 0.0f;
			float padding = 0.0f;
		};

		struct BoneTransformData
		{
			std::array<Math::Matrix4, MAX_BONES> boneTransforms;
		};

		Graphics::VertexShader mVertexShader;
		Graphics::PixelShader mPixelShader;
		Graphics::Sampler mSampler;
		Graphics::TypedConstantBuffer<TransformData> mTransformBuffer;
		Graphics::TypedConstantBuffer<Graphics::DirectionalLight> mLightBuffer;
		Graphics::TypedConstantBuffer<Graphics::LocalLights> mLocalLightBuffer;
		Graphics::TypedConstantBuffer<Graphics::Material> mMaterialBuffer;
		Graphics::TypedConstantBuffer<SettingsData> mSettingsBuffer;
		Graphics::TypedConstantBuffer<Math::Matrix4> mShadowBuffer;
		Graphics::TypedConstantBuffer<BoneTransformData> mBoneTransformBuffer;
		BoneTransformData mBoneTransformData{};

		Graphics::DirectionalLight mDirectionalLight
		{
			{ 0.577f, -0.577f, 0.577f }, 0.0f,
			{ 0.4f, 0.4f, 0.4f, 1.0f }, { 0.75f, 0.75f, 0.75f, 1.0f }, { 0.3f, 0.3f, 0.3f, 1.0f }
		};

		Graphics::LocalLights mLocalLights;

		std::map<std::filesystem::path, std::unique_ptr<Graphics::Model>> mModels;
		std::vector<const ModelComponent*> mComponents;
		size_t mDrawnCount = 0;
	};
}

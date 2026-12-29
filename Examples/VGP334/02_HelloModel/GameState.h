#pragma once

#include <OmegaEngine/Inc/Omega.h>

class GameState : public Omega::AppState
{
public:
	void Initialize() override;
	void Terminate() override;

	void Update(float deltaTime) override;
	void Render() override;
	void DebugUI() override;

private:
	void DrawDepthMap();
	void DrawScene();

private:
	Omega::Graphics::Camera mDefaultCamera;
	Omega::Graphics::Camera mDebugCamera;
	Omega::Graphics::Camera mLightCamera;
	Omega::Graphics::Camera* mActiveCamera = nullptr;

	Omega::Math::Matrix4 mLightProjectMatrix;

	std::vector<Omega::Math::Vector3> mViewFrustumVertices;

	struct TransformData
	{
		Omega::Math::Matrix4 world = Omega::Math::Matrix4::Identity;
		Omega::Math::Matrix4 wvp = Omega::Math::Matrix4::Identity;
		Omega::Math::Vector3 viewPosition = Omega::Math::Vector3::Zero;
		float padding = 0.0f;
	};

	struct SettingsData
	{
		float specularMapWeight = 1.0f;
		float bumpMapWeight = 1.0f;
		float normalMapWeight = 1.0f;
		float aoMapWeight = 1.0f;
		float brightness = 1.0f;
		int useShadow = 1;
		float depthBias = 0.0f;
		float padding = 0.0f;
	};

	using TransformBuffer = Omega::Graphics::TypedConstantBuffer<TransformData>;
	using LightBuffer = Omega::Graphics::TypedConstantBuffer<Omega::Graphics::DirectionalLight>;
	using MaterialBuffer = Omega::Graphics::TypedConstantBuffer<Omega::Graphics::Material>;
	using SettingsBuffer = Omega::Graphics::TypedConstantBuffer<SettingsData>;
	using DepthMapConstantBuffer = Omega::Graphics::TypedConstantBuffer<Omega::Math::Matrix4>;
	using ShadowConstantBuffer = Omega::Graphics::TypedConstantBuffer<Omega::Math::Matrix4>;

	TransformBuffer mTransformBuffer;
	LightBuffer mLightBuffer;
	MaterialBuffer mMaterialBuffer;
	SettingsBuffer mSettingsBuffer;

	Omega::Graphics::DirectionalLight mDirectionalLight;
	Omega::Graphics::Material mMaterial;

	Omega::Graphics::VertexShader mVertexShader;
	Omega::Graphics::PixelShader mPixelShader;

	Omega::Graphics::Sampler mSampler;

	SettingsData mSettings;

	// Shadow
	Omega::Graphics::RenderTarget mDepthMapRenderTarget;
	Omega::Graphics::VertexShader mDepthMapVertexShader;
	Omega::Graphics::PixelShader mDepthMapPixelShader;
	DepthMapConstantBuffer mDepthMapConstantBuffer;
	ShadowConstantBuffer mShadowConstantBuffer;

	//Model
	Omega::Graphics::Model mModel;
	Omega::Graphics::Animation mAnimation;
	float mAnimationTime = 0.0f;
	std::vector<Omega::Math::Matrix4> mBoneMatrices;
	bool mIsSkeleton = false;

	// Skeleton bind pose Buffer
	struct BoneTransformData
	{
		Omega::Math::Matrix4 boneTransforms[256];
	};

	BoneTransformData mBoneTransformData;

	using BoneTransformBuffer = Omega::Graphics::TypedConstantBuffer<BoneTransformData>;
	BoneTransformBuffer mBoneTransformBuffer;
};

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

	void DrawScene();
	void PostProcess();

private:
	Omega::Skydome mSkydome;

	Omega::Graphics::Camera mCamera;

	Omega::Graphics::Mesh mMesh;
	Omega::Graphics::Mesh mMeshMoon;

	Omega::Graphics::MeshBuffer mMeshBufferMoon;
	Omega::Graphics::MeshBuffer mMeshBuffer;
	Omega::Graphics::MeshBuffer mMeshClouds;
	Omega::Graphics::Sampler mSamplers;
	std::optional<Omega::Graphics::Texture> mDisplacementTexture;
	std::optional<Omega::Graphics::Texture> mDifuseTexture;
	std::optional<Omega::Graphics::Texture> mSpecularTexture;
	std::optional<Omega::Graphics::Texture> mNormalMap;
	std::optional<Omega::Graphics::Texture> mClouds;
	std::optional<Omega::Graphics::Texture> mNightLights;
	std::optional<Omega::Graphics::Texture> mMoonTexture;

	struct TransformData
	{
		Omega::Math::Matrix4 world;
		Omega::Math::Matrix4 wvp;
		Omega::Math::Vector3 viewPosition;
		float padding;
	};

	struct SettingsData
	{
		float specularWeight = 1.0f;
		float bumpMapWeight = 1.0f;
		float normalMapWeight = 1.0f;
		float padding;
	};

	struct SettingsMoonData
	{
		float specularWeight = 1.0f;
		float bumpMapWeight = 0.0f;
		float normalMapWeight = 0.0f;
		float padding;
	};

	using TransformBuffer = Omega::Graphics::TypedConstantBuffer<TransformData>;
	using LightBuffer = Omega::Graphics::TypedConstantBuffer<Omega::Graphics::DirectionalLight>;
	using MaterialBuffer = Omega::Graphics::TypedConstantBuffer<Omega::Graphics::Material>;
	
	using SettingsDataBuffer = Omega::Graphics::TypedConstantBuffer<SettingsData>;
	using SettingsMoonDataBuffer = Omega::Graphics::TypedConstantBuffer<SettingsMoonData>;

	SettingsDataBuffer mSettingsDataBuffer;
	SettingsMoonDataBuffer mSettingsMoonDataBuffer;

	TransformBuffer mTransformBuffer;
	LightBuffer mLightBuffer;
	MaterialBuffer mMaterialBuffer;

	SettingsData mSettingsData;
	SettingsMoonData mSettingsMoonData;
	Omega::Graphics::DirectionalLight mDirectionalLight;
	Omega::Graphics::Material mMaterial;

	Omega::Graphics::VertexShader mEarthVertexShader;
	Omega::Graphics::PixelShader mEarthPixelShader;
	
	Omega::Graphics::VertexShader mCloudVertexShader;
	Omega::Graphics::PixelShader mCloudPixelShader;

	Omega::Graphics::VertexShader mVSMoon;
	Omega::Graphics::PixelShader mPSMoon;

	Omega::Graphics::BlendState mBlendState;	

	Omega::Math::Vector3 mRotation = 0.0f;
	Omega::Math::Vector3 mMoonRotation = 0.0f;
	float mCloudRotation = 0.0f;

	// Post processing
	Omega::Graphics::RenderTarget mRenderTarget;
	Omega::Graphics::MeshPX mScreenQuad;
	Omega::Graphics::MeshBuffer mScreenQuadBuffer;
	Omega::Graphics::VertexShader mPostProcessingVertexShader;
	Omega::Graphics::PixelShader mPostProcessingPixelShader;

	// ImGui
	std::vector<float> mVecFrames;
	const size_t mMaxFrameSize = 100;
};

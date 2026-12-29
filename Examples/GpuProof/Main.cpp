#include <OmegaEngine/Inc/Omega.h>

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	// A triangle with a color in each corner, next to a textured cube that turns.
	// Also an animated model, a grid, a sprite and a text.
	class GpuProofState : public AppState
	{
	public:
		void Initialize() override
		{
			GraphicsSystem::Get()->get().SetClearColor({ 0.1f, 0.1f, 0.15f, 1.0f });
			mCamera.SetNearPlane(0.1f);
			mCamera.SetFarPlane(100.0f);

			const VertexPC triangle[] =
			{
				{ { 0.0f, 1.0f, 0.0f }, Colors::Red },
				{ { 1.0f, -1.0f, 0.0f }, Colors::Lime },
				{ { -1.0f, -1.0f, 0.0f }, Colors::Blue }
			};
			mTriangle.Initialize(triangle, static_cast<uint32_t>(std::size(triangle)));
			mColorVertexShader.Initialize("../../Assets/Shaders/DoTransform.fx", VertexPC::Format);
			mColorPixelShader.Initialize("../../Assets/Shaders/DoTransform.fx");

			mCube.Initialize(MeshBuilder::CreateCubePX());
			mTextureVertexShader.Initialize("../../Assets/Shaders/DoTexturing.fx", VertexPX::Format);
			mTexturePixelShader.Initialize("../../Assets/Shaders/DoTexturing.fx");
			mTexture = std::make_unique<Texture>("../../Assets/Images/Sprites/flower.png");
			mSampler.Initialize(Sampler::Filter::Point, Sampler::AddressMode::Clamp);

			mModel.Initialize("../../Assets/Models/Capoeira/Capoeira.model");
			mAnimator.Initialize(mModel);
			mAnimator.PlayAnimation(0);
			mModelVertexShader.Initialize("../../Assets/Shaders/Standard.fx", BoneVertex::Format);
			mModelPixelShader.Initialize("../../Assets/Shaders/Standard.fx");
			mModelSampler.Initialize(Sampler::Filter::Linear, Sampler::AddressMode::Wrap);
			mModelTransformBuffer.Initialize();
			mLightBuffer.Initialize();
			mMaterialBuffer.Initialize();
			mSettingsBuffer.Initialize();
			mBoneBuffer.Initialize();

			mTransformBuffer.Initialize();
			mSprite = RendererManager::Get()->get().LoadTexture("Sprites/tree0.png");
		}

		void Terminate() override
		{
			RendererManager::Get()->get().ClearAllTextures();
			mTransformBuffer.Terminate();
			mBoneBuffer.Terminate();
			mSettingsBuffer.Terminate();
			mMaterialBuffer.Terminate();
			mLightBuffer.Terminate();
			mModelTransformBuffer.Terminate();
			mModelSampler.Terminate();
			mModelPixelShader.Terminate();
			mModelVertexShader.Terminate();
			mAnimator.Terminate();
			mModel.Terminate();
			mSampler.Terminate();
			mTexture.reset();
			mTexturePixelShader.Terminate();
			mTextureVertexShader.Terminate();
			mCube.Terminate();
			mColorPixelShader.Terminate();
			mColorVertexShader.Terminate();
			mTriangle.Terminate();
		}

		void Update(float deltaTime) override
		{
			mAngle += deltaTime;
			mAnimator.Update(deltaTime);
		}

		void Render() override
		{
			const Matrix4 viewProjection = mCamera.GetViewMatrix() * mCamera.GetPerspectiveMatrix();
			mTransformBuffer.BindVS();

			mColorVertexShader.Bind();
			mColorPixelShader.Bind();
			mTransformBuffer.Update(Transpose(Matrix4::Translation({ -2.0f, 0.0f, 6.0f }) * viewProjection));
			mTriangle.Draw();

			mTextureVertexShader.Bind();
			mTexturePixelShader.Bind();
			mTexture->BindPS();
			mSampler.BindPS();
			Matrix4 cubeWorld = Matrix4::RotationY(mAngle) * Matrix4::RotationX(-0.5f * mAngle) * Matrix4::Translation({ 2.0f, 0.0f, 6.0f });
			mTransformBuffer.Update(Transpose(cubeWorld * viewProjection));
			mCube.Draw();

			DrawModel(viewProjection);

			for (int i = -10; i <= 10; ++i)
			{
				const float position = static_cast<float>(i);
				SimpleDraw::AddLine({ position, -2.0f, 1.0f }, { position, -2.0f, 21.0f }, Colors::DarkGray);
				SimpleDraw::AddLine({ -10.0f, -2.0f, position + 11.0f }, { 10.0f, -2.0f, position + 11.0f }, Colors::DarkGray);
			}
			SimpleDraw::Render(mCamera);

			auto& renderer = RendererManager::Get()->get();
			renderer.DrawSprite(mSprite, { 40.0f, 90.0f }, mAngle);
			renderer.DrawScreenText(L"Tri\u00E2ngulo, cubo, modelo, grade, sprite e texto", { 80.0f, 76.0f }, 24.0f, Colors::White);
		}

	private:
		// The constant buffers of Standard.fx
		struct ModelTransform
		{
			Matrix4 world;
			Matrix4 worldViewProjection;
			Vector3 viewPosition;
			float padding = 0.0f;
		};
		struct Settings
		{
			float specularMapWeight = 0.0f;
			float bumpMapWeight = 0.0f;
			float normalMapWeight = 0.0f;
			float aoMapWeight = 0.0f;
			float brightness = 2.0f;
			int useShadow = 0;
			float depthBias = 0.0f;
			float padding = 0.0f;
		};
		struct Bones
		{
			Matrix4 transforms[256];
		};

		void DrawModel(const Matrix4& viewProjection)
		{
			mModelVertexShader.Bind();
			mModelPixelShader.Bind();
			mModelSampler.BindPS();

			// The model is about 180 units tall
			Matrix4 world = Matrix4::Scaling(0.015f) * Matrix4::Translation({ 0.5f, -2.0f, 6.0f });
			mModelTransformBuffer.Update({ Transpose(world), Transpose(world * viewProjection), mCamera.GetPosition() });
			mModelTransformBuffer.BindVS(0);
			mLightBuffer.Update({ Normalize(Vector3{ 1.0f, -1.0f, 1.0f }), 0.0f, Colors::Gray, Colors::White, Colors::Black });
			mLightBuffer.BindVS(1);
			mLightBuffer.BindPS(1);
			mMaterialBuffer.Update({ Colors::White, Colors::White, Colors::White, 10.0f });
			mMaterialBuffer.BindPS(2);
			mSettingsBuffer.Update({});
			mSettingsBuffer.BindVS(3);
			mSettingsBuffer.BindPS(3);
			std::ranges::copy(mAnimator.GetBoneMatrices(), mBones.transforms);
			mBoneBuffer.Update(mBones);
			mBoneBuffer.BindVS(5);
			mModel.Draw();
		}

		Camera mCamera;
		MeshBuffer mTriangle;
		MeshBuffer mCube;
		VertexShader mColorVertexShader;
		PixelShader mColorPixelShader;
		VertexShader mTextureVertexShader;
		PixelShader mTexturePixelShader;
		std::unique_ptr<Texture> mTexture;
		Sampler mSampler;
		TypedConstantBuffer<Matrix4> mTransformBuffer;
		Model mModel;
		Animator mAnimator;
		VertexShader mModelVertexShader;
		PixelShader mModelPixelShader;
		Sampler mModelSampler;
		TypedConstantBuffer<ModelTransform> mModelTransformBuffer;
		TypedConstantBuffer<DirectionalLight> mLightBuffer;
		TypedConstantBuffer<Material> mMaterialBuffer;
		TypedConstantBuffer<Settings> mSettingsBuffer;
		TypedConstantBuffer<Bones> mBoneBuffer;
		Bones mBones{};
		TextureId mSprite = 0;
		float mAngle = 0.0f;
	};
}

int main()
{
	MainApp().AddState<GpuProofState>("GpuProof");
	MainApp().Run({ "SDL GPU: triangle, cube and model", 1280, 720, true });
	return 0;
}

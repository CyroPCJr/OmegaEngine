#include <OmegaEngine/Inc/Omega.h>

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	// A triangle with a color in each corner, next to a textured cube that turns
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

			mTransformBuffer.Initialize();
		}

		void Terminate() override
		{
			mTransformBuffer.Terminate();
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
		}

	private:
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
		float mAngle = 0.0f;
	};
}

int main()
{
	MainApp().AddState<GpuProofState>("GpuProof");
	MainApp().Run({ "SDL GPU: triangle and cube", 1280, 720, true });
	return 0;
}

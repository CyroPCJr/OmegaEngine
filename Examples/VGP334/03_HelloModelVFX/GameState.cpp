#include "GameState.h"

#include <imgui.h>

using namespace Omega::Graphics;
using namespace Omega::Input;
using namespace Omega::Math;

namespace
{
	void SimpleDrawCamera(const Camera& camera)
	{
		auto defaultMatView = camera.GetViewMatrix();
		Vector3 cameraPosition = camera.GetPosition();
		Vector3 cameraRight = { defaultMatView._11, defaultMatView._21, defaultMatView._31 };
		Vector3 cameraUp = { defaultMatView._12, defaultMatView._22, defaultMatView._32 };
		Vector3 cameraLook = { defaultMatView._13, defaultMatView._23, defaultMatView._33 };
		//SimpleDraw::AddSphere(cameraPosition, 0.1f, Colors::White, 6, 8);
		SimpleDraw::AddLine(cameraPosition, cameraPosition + cameraRight, Colors::Red);
		SimpleDraw::AddLine(cameraPosition, cameraPosition + cameraUp, Colors::Green);
		SimpleDraw::AddLine(cameraPosition, cameraPosition + cameraLook, Colors::Blue);
	}
}

void GameState::Initialize()
{
	GraphicsSystem::Get()->get().SetClearColor(Colors::Black);

	mDefaultCamera.SetNearPlane(0.1f);
	mDefaultCamera.SetFarPlane(1000.0f);
	mDefaultCamera.SetPosition({ 600.0f, 150.0f, 50.0f });
	mDefaultCamera.SetLookAt({ 600.0f, 100.0f, 1000.0f });

	mDebugCamera.SetNearPlane(0.001f);
	mDebugCamera.SetFarPlane(1000.0f);
	mDebugCamera.SetPosition({ 0.0f, 10.0f, -30.0f });
	mDebugCamera.SetLookAt({ 0.0f, 0.0f, 0.0f });

	mLightCamera.SetDirection(Normalize({ 1.0f, -1.0f, 1.0f }));
	mLightCamera.SetNearPlane(1.0f);
	mLightCamera.SetFarPlane(200.0f);
	mLightCamera.SetFov(1.0f);
	mLightCamera.SetAspectRatio(1.0f);

	mActiveCamera = &mDefaultCamera;

	mTransformBuffer.Initialize();
	mLightBuffer.Initialize();
	mMaterialBuffer.Initialize();
	mSettingsBuffer.Initialize();

	mDirectionalLight.direction = Normalize({ 1.0f, -1.0f, 1.0f });
	mDirectionalLight.ambient = { 0.2f, 0.2f, 0.2f, 1.0f };
	mDirectionalLight.diffuse = { 0.75f, 0.75f, 0.75f, 1.0f };
	mDirectionalLight.specular = { 0.5f, 0.5f, 0.5f, 1.0f };

	mMaterial.ambient = Colors::White;
	mMaterial.diffuse = Colors::White;
	mMaterial.specular = Colors::White;
	mMaterial.power = 10.0f;

	mSettings.specularMapWeight = 1.0f;
	mSettings.bumpMapWeight = 0.0f;
	mSettings.normalMapWeight = 0.0f;
	mSettings.aoMapWeight = 1.0f;
	mSettings.brightness = 1.0f;
	mSettings.useShadow = 1;
	mSettings.depthBias = 0.0003f;

	mVertexShader.Initialize("../../Assets/Shaders/Standard.fx", BoneVertex::Format);
	mPixelShader.Initialize("../../Assets/Shaders/Standard.fx");

	mSampler.Initialize(Sampler::Filter::Anisotropic, Sampler::AddressMode::Wrap);

	constexpr uint32_t depthMapSize = 4096;
	mDepthMapRenderTarget.Initialize(depthMapSize, depthMapSize, RenderTarget::Format::RGBA_U32);

	mDepthMapVertexShader.Initialize("../../Assets/Shaders/DepthMap.fx", Vertex::Format);
	mDepthMapPixelShader.Initialize("../../Assets/Shaders/DepthMap.fx");
	mDepthMapConstantBuffer.Initialize();
	mShadowConstantBuffer.Initialize();

	mModelStartPosition = { 600.0f, 6.0f, 600.0f };
	mModel2_StartPosition = { 800.0f, 6.0f, 600.0f };
	mModel3_StartPosition = { 400.0f, 6.0f, 600.0f };
	// Initialize and load model from assimp
	mModel.Initialize("../../Assets/Models/Samba/SambaDancing.model");
	// The same character, so she can use their animations too
	for (const char* fileName : { "../../Assets/Models/Capoeira/Capoeira.model", "../../Assets/Models/JumpAttack.model" })
	{
		if (!ModelLoader::AddAnimations(fileName, mModel))
		{
			LOG("[HelloModelVFX] No animations from %s", fileName);
		}
	}
	mAnimator.Initialize(mModel);
	mAnimator.PlayAnimation(0);

	mModel2.Initialize("../../Assets/Models/Taunt/Taunt.model");
	mAnimatorModel2.Initialize(mModel2);
	mAnimatorModel2.PlayAnimation(0);

	mModel3.Initialize("../../Assets/Models/Breaking_Dance/Breakdance.model");
	mAnimatorModel3.Initialize(mModel3);
	mAnimatorModel3.PlayAnimation(0);

	mBoneTransformBuffer.Initialize();

	// Load terrain
	mTerrain.Initialize(1200, 1200, 1.0f);
	mTerrain.SetHeightScale(30.0f);

	mSkydome.Initialize("hdri_sky.jpg");
	mVecFrames.reserve(mMaxFrameSize);
}

void GameState::Terminate()
{
	mSkydome.Terminate();
	mTerrain.Terminate();

	// Bone ConstantBuffer
	mBoneTransformBuffer.Terminate();

	// Model
	mAnimatorModel3.Terminate();
	mModel3.Terminate();
	mAnimatorModel2.Terminate();
	mModel2.Terminate();
	mAnimator.Terminate();
	mModel.Terminate();

	mShadowConstantBuffer.Terminate();
	mDepthMapConstantBuffer.Terminate();
	mDepthMapPixelShader.Terminate();
	mDepthMapVertexShader.Terminate();
	mDepthMapRenderTarget.Terminate();

	mSampler.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
	mSettingsBuffer.Terminate();
	mMaterialBuffer.Terminate();
	mLightBuffer.Terminate();
	mTransformBuffer.Terminate();
}

void GameState::Update(float deltaTime)
{
	auto& inputSystem = InputSystem::Get()->get();

	const float kMoveSpeed = inputSystem.IsKeyDown(KeyCode::LSHIFT) ? 100.0f : 10.0f;
	const float kTurnSpeed = 1.0f;

	if (inputSystem.IsKeyDown(KeyCode::W))
	{
		mActiveCamera->Walk(kMoveSpeed * deltaTime);
	}

	if (inputSystem.IsKeyDown(KeyCode::S))
	{
		mActiveCamera->Walk(-kMoveSpeed * deltaTime);
	}
	if (inputSystem.IsKeyDown(KeyCode::D))
	{
		mActiveCamera->Strafe(kMoveSpeed * deltaTime);
	}
	if (inputSystem.IsKeyDown(KeyCode::A))
	{
		mActiveCamera->Strafe(-kMoveSpeed * deltaTime);
	}
	if (inputSystem.IsMouseDown(MouseButton::RBUTTON))
	{
		mActiveCamera->Yaw(inputSystem.GetMouseMoveX() * kTurnSpeed * deltaTime);
		mActiveCamera->Pitch(inputSystem.GetMouseMoveY() * kTurnSpeed * deltaTime);
	}

	mSkydome.Update(*mActiveCamera);

	mAnimator.ShowSkeleton(mIsSkeleton);
	mAnimator.Update(deltaTime);

	mAnimatorModel2.ShowSkeleton(mIsSkeleton);
	mAnimatorModel2.Update(deltaTime);

	mAnimatorModel3.ShowSkeleton(mIsSkeleton);
	mAnimatorModel3.Update(deltaTime);

	mLightCamera.SetDirection(mDirectionalLight.direction);

	mViewFrustumVertices =
	{
		// Near plane
		{ -1.0f, -1.0f, 0.0f },
		{ -1.0f,  1.0f, 0.0f },
		{  1.0f,  1.0f, 0.0f },
		{  1.0f, -1.0f, 0.0f },

		// Far plane
		{ -1.0f, -1.0f, 1.0f },
		{ -1.0f,  1.0f, 1.0f },
		{  1.0f,  1.0f, 1.0f },
		{  1.0f, -1.0f, 1.0f },
	};

	auto defaultMatView = mDefaultCamera.GetViewMatrix();
	auto defaultMatProj = mDefaultCamera.GetPerspectiveMatrix();
	auto invViewProj = Inverse(defaultMatView * defaultMatProj);
	for (auto& vertex : mViewFrustumVertices)
	{
		vertex = TransformCoord(vertex, invViewProj);
	}

	const auto& lightLook = mLightCamera.GetDirection();
	auto lightSide = Normalize(Cross(Vector3::YAxis, lightLook));
	auto lightUp = Normalize(Cross(lightLook, lightSide));
	float minX = FLT_MAX, maxX = -FLT_MAX;
	float minY = FLT_MAX, maxY = -FLT_MAX;
	float minZ = FLT_MAX, maxZ = -FLT_MAX;
	for (auto& vertex : mViewFrustumVertices)
	{
		float projectX = Dot(lightSide, vertex);
		minX = Min(minX, projectX);
		maxX = Max(maxX, projectX);
		float projectY = Dot(lightUp, vertex);
		minY = Min(minY, projectY);
		maxY = Max(maxY, projectY);
		float projectZ = Dot(lightLook, vertex);
		minZ = Min(minZ, projectZ);
		maxZ = Max(maxZ, projectZ);
	}
	mLightCamera.SetPosition(
		lightSide * (minX + maxX) * 0.5f +
		lightUp * (minY + maxY) * 0.5f +
		lightLook * (minZ + maxZ) * 0.5f
	);
	// The camera is in the middle of the frustum, so the distances start there
	mLightCamera.SetNearPlane((minZ - maxZ) * 0.5f - 300.0f);
	mLightCamera.SetFarPlane((maxZ - minZ) * 0.5f);
	mLightProjectMatrix = mLightCamera.GetOrthoGraphiMatrix(maxX - minX, maxY - minY);

	auto v0 = lightSide * minX + lightUp * minY + lightLook * minZ;
	auto v1 = lightSide * minX + lightUp * maxY + lightLook * minZ;
	auto v2 = lightSide * maxX + lightUp * maxY + lightLook * minZ;
	auto v3 = lightSide * maxX + lightUp * minY + lightLook * minZ;
	auto v4 = lightSide * minX + lightUp * minY + lightLook * maxZ;
	auto v5 = lightSide * minX + lightUp * maxY + lightLook * maxZ;
	auto v6 = lightSide * maxX + lightUp * maxY + lightLook * maxZ;
	auto v7 = lightSide * maxX + lightUp * minY + lightLook * maxZ;

	SimpleDraw::AddLine(v0, v1, Colors::Yellow);
	SimpleDraw::AddLine(v1, v2, Colors::Yellow);
	SimpleDraw::AddLine(v2, v3, Colors::Yellow);
	SimpleDraw::AddLine(v3, v0, Colors::Yellow);

	SimpleDraw::AddLine(v0, v4, Colors::Red);
	SimpleDraw::AddLine(v1, v5, Colors::Red);
	SimpleDraw::AddLine(v2, v6, Colors::Red);
	SimpleDraw::AddLine(v3, v7, Colors::Red);

	SimpleDraw::AddLine(v4, v5, Colors::Red);
	SimpleDraw::AddLine(v5, v6, Colors::Red);
	SimpleDraw::AddLine(v6, v7, Colors::Red);
	SimpleDraw::AddLine(v7, v4, Colors::Red);

	SimpleDrawCamera(mLightCamera);
}

void GameState::Render()
{
	// Black is the farthest depth, so nothing outside of the model has a shadow
	mDepthMapRenderTarget.BeginRender(Colors::Black);
	DrawDepthMap();
	mDepthMapRenderTarget.EndRender();

	DrawScene();
}

void GameState::DebugUI()
{
	mTerrain.DrawEditorUI();

	ImGui::Begin("Settings", nullptr, ImGuiWindowFlags_AlwaysAutoResize);

	ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);
	float fps = ImGui::GetIO().Framerate; //Get frames
	const size_t frameSize = mVecFrames.size();
	if (frameSize > mMaxFrameSize) //Max seconds to show
	{
		for (size_t i = 1; i < frameSize; ++i)
		{
			mVecFrames[i - 1] = mVecFrames[i];
		}
		mVecFrames[frameSize - 1] = fps;
	}
	else
	{
		mVecFrames.push_back(fps);
	}
	ImGui::PlotLines("##Frames", mVecFrames.data(), static_cast<int>(mVecFrames.size()), 0, nullptr, 0.0f, 300.0f, ImVec2(250.0f, 30.0f));

	ImGui::Text("Models drawn: %d of 3", mDrawnModels);
	ImGui::Text("Animation of the dancer in the middle");
	ImGui::SliderFloat("Blend time", &mBlendTime, 0.0f, 2.0f);
	const char* animationNames[] = { "Samba", "Capoeira", "Jump attack" };
	const size_t animationCount = std::min(std::size(animationNames), mModel.animationSet.clips.size());
	for (size_t i = 0; i < animationCount; ++i)
	{
		if (ImGui::Button(animationNames[i]))
		{
			mAnimator.PlayAnimation(i, mBlendTime);
		}
		ImGui::SameLine();
	}
	if (ImGui::Checkbox("Stop", &mStopAnimation))
	{
		mAnimator.StopAnimation(mStopAnimation);
	}

	ImGui::Checkbox("Set time", &mSetTimeCheck);
	if (mSetTimeCheck)
	{
		ImGui::SliderFloat("Set Time", &mSetTime, 0.0f, mAnimator.GetMaxDuration());
		mAnimator.SetTime(mSetTime);
		mAnimatorModel2.SetTime(mSetTime);
		mAnimatorModel3.SetTime(mSetTime);
	}

	ImGui::Checkbox("Show Skeleton", &mIsSkeleton);
	ImGui::End();
}

void GameState::DrawDepthMap()
{
	mDepthMapVertexShader.Bind();
	mDepthMapPixelShader.Bind();

	auto matViewLight = mLightCamera.GetViewMatrix();
	auto matProjLight = mLightProjectMatrix;

	mDepthMapConstantBuffer.BindVS(0);

	auto matWorld = Matrix4::Translation(mModelStartPosition);
	auto wvp = Transpose(matWorld * matViewLight * matProjLight);

	mDepthMapConstantBuffer.Update(wvp);

	mModel.Draw();
}

void GameState::DrawScene()
{
	mSkydome.Render(*mActiveCamera);

	mLightBuffer.Update(mDirectionalLight);
	mLightBuffer.BindVS(1);
	mLightBuffer.BindPS(1);

	mMaterialBuffer.Update(mMaterial);
	mMaterialBuffer.BindVS(2);
	mMaterialBuffer.BindPS(2);

	mSettingsBuffer.Update(mSettings);
	mSettingsBuffer.BindVS(3);
	mSettingsBuffer.BindPS(3);

	mSampler.BindVS();
	mSampler.BindPS();

	mDepthMapRenderTarget.BindPS(5);

	mVertexShader.Bind();
	mPixelShader.Bind();

	mTransformBuffer.BindVS(0);
	mShadowConstantBuffer.BindVS(4);

	mBoneTransformBuffer.BindVS(5);

	mDrawnModels = 0;
	DrawModel(mModel, mAnimator, mModelStartPosition);
	DrawModel(mModel2, mAnimatorModel2, mModel2_StartPosition);
	DrawModel(mModel3, mAnimatorModel3, mModel3_StartPosition);

	mTerrain.SetDirectionalLight(mDirectionalLight);
	mTerrain.Render(*mActiveCamera);

	SimpleDraw::AddLine(mViewFrustumVertices[0], mViewFrustumVertices[1], Colors::White);
	SimpleDraw::AddLine(mViewFrustumVertices[1], mViewFrustumVertices[2], Colors::White);
	SimpleDraw::AddLine(mViewFrustumVertices[2], mViewFrustumVertices[3], Colors::White);
	SimpleDraw::AddLine(mViewFrustumVertices[3], mViewFrustumVertices[0], Colors::White);

	SimpleDraw::AddLine(mViewFrustumVertices[0], mViewFrustumVertices[4], Colors::White);
	SimpleDraw::AddLine(mViewFrustumVertices[1], mViewFrustumVertices[5], Colors::White);
	SimpleDraw::AddLine(mViewFrustumVertices[2], mViewFrustumVertices[6], Colors::White);
	SimpleDraw::AddLine(mViewFrustumVertices[3], mViewFrustumVertices[7], Colors::White);

	SimpleDraw::AddLine(mViewFrustumVertices[4], mViewFrustumVertices[5], Colors::White);
	SimpleDraw::AddLine(mViewFrustumVertices[5], mViewFrustumVertices[6], Colors::White);
	SimpleDraw::AddLine(mViewFrustumVertices[6], mViewFrustumVertices[7], Colors::White);
	SimpleDraw::AddLine(mViewFrustumVertices[7], mViewFrustumVertices[4], Colors::White);

	SimpleDrawCamera(mDefaultCamera);
	SimpleDraw::Render(*mActiveCamera);
}

void GameState::DrawModel(const Model& model, const Animator& animator, const Vector3& position)
{
	const auto& boneMatrices = animator.GetBoneMatrices();
	if (mIsSkeleton)
	{
		DrawSkeleton(model.skeleton, boneMatrices, position);
		return;
	}

	auto matWorld = Matrix4::Translation(position);
	if (!model.IsVisible(mActiveCamera->GetFrustum(), matWorld, boneMatrices)) return;

	++mDrawnModels;
	TransformData transformData;
	transformData.world = Transpose(matWorld);
	transformData.wvp = Transpose(matWorld * mActiveCamera->GetViewMatrix() * mActiveCamera->GetPerspectiveMatrix());
	transformData.viewPosition = mActiveCamera->GetPosition();
	mTransformBuffer.Update(transformData);

	mShadowConstantBuffer.Update(Transpose(matWorld * mLightCamera.GetViewMatrix() * mLightProjectMatrix));

	std::ranges::copy(boneMatrices, mBoneTransformData.boneTransforms);
	mBoneTransformBuffer.Update(mBoneTransformData);

	model.Draw();
}

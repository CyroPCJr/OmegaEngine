#include "Precompiled.h"
#include "RenderService.h"

#include "AnimatorComponent.h"
#include "CameraService.h"
#include "GameObject.h"
#include "GameWorld.h"
#include "ModelComponent.h"
#include "TransformComponent.h"

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

META_DERIVED_BEGIN(RenderService, Service)
	META_NO_FIELD
META_CLASS_END

void RenderService::Initialize()
{
	mVertexShader.Initialize("../../Assets/Shaders/Standard.fx", BoneVertex::Format);
	mPixelShader.Initialize("../../Assets/Shaders/Standard.fx");
	mSampler.Initialize(Sampler::Filter::Anisotropic, Sampler::AddressMode::Wrap);
	mTransformBuffer.Initialize();
	mLightBuffer.Initialize();
	mLocalLightBuffer.Initialize();
	mMaterialBuffer.Initialize();
	mSettingsBuffer.Initialize();
	mShadowBuffer.Initialize();
	mBoneTransformBuffer.Initialize();
}

void RenderService::Terminate()
{
	OMEGAASSERT(mComponents.empty(), "[RenderService] -- There are still objects with models.");
	for (const auto& [fileName, model] : mModels)
	{
		model->Terminate();
	}
	mModels.clear();

	mBoneTransformBuffer.Terminate();
	mShadowBuffer.Terminate();
	mSettingsBuffer.Terminate();
	mMaterialBuffer.Terminate();
	mLocalLightBuffer.Terminate();
	mLightBuffer.Terminate();
	mTransformBuffer.Terminate();
	mSampler.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
}

void RenderService::Render()
{
	mDrawnCount = 0;
	if (mComponents.empty()) return;

	const auto* cameraService = GetWorld().GetService<CameraService>();
	OMEGAASSERT(cameraService != nullptr, "[RenderService] -- The world needs a CameraService.");
	if (cameraService == nullptr) return;

	const Camera& camera = cameraService->GetActiveCamera();
	const Matrix4 viewProjection = camera.GetViewMatrix() * camera.GetPerspectiveMatrix();
	const Frustum frustum = Frustum::FromViewProjection(viewProjection);

	mVertexShader.Bind();
	mPixelShader.Bind();
	mSampler.BindVS();
	mSampler.BindPS();
	mTransformBuffer.BindVS(0);
	mLightBuffer.Update(mDirectionalLight);
	mLightBuffer.BindVS(1);
	mLightBuffer.BindPS(1);
	mLocalLightBuffer.Update(mLocalLights);
	mLocalLightBuffer.BindPS(6);
	mMaterialBuffer.BindVS(2);
	mMaterialBuffer.BindPS(2);
	mSettingsBuffer.Update({});
	mSettingsBuffer.BindVS(3);
	mSettingsBuffer.BindPS(3);
	mShadowBuffer.BindVS(4);
	mBoneTransformBuffer.BindVS(5);

	for (const ModelComponent* component : mComponents)
	{
		const GameObject& gameObject = component->GetOwner();
		Matrix4 world = gameObject.GetComponent<TransformComponent>()->GetWorldMatrix();
		std::span<const Matrix4> boneTransforms = component->GetBindPose();
		if (const auto* animator = gameObject.GetComponent<AnimatorComponent>(); animator != nullptr && !animator->GetPose().empty())
		{
			boneTransforms = animator->GetPose();
		}
		if (!component->GetModel()->IsVisible(frustum, world, boneTransforms)) continue;

		++mDrawnCount;
		mTransformBuffer.Update({ Transpose(world), Transpose(world * viewProjection), camera.GetPosition() });
		mMaterialBuffer.Update(component->material);
		if (!boneTransforms.empty())
		{
			OMEGAASSERT(boneTransforms.size() <= MAX_BONES, "[RenderService] -- The model has too many bones: %zu", boneTransforms.size());
			std::ranges::copy(boneTransforms.first(std::min(boneTransforms.size(), MAX_BONES)), mBoneTransformData.boneTransforms.begin());
			mBoneTransformBuffer.Update(mBoneTransformData);
		}

		component->GetModel()->Draw();
	}
}

const Model& RenderService::LoadModel(const std::filesystem::path& fileName)
{
	auto& model = mModels[fileName];
	if (model == nullptr)
	{
		model = std::make_unique<Model>();
		model->Initialize(fileName);
	}
	return *model;
}

bool RenderService::AddAnimations(const std::filesystem::path& modelFileName, const std::filesystem::path& animationFileName)
{
	LoadModel(modelFileName);
	return ModelLoader::AddAnimations(animationFileName, *mModels[modelFileName]);
}

void RenderService::Register(const ModelComponent& component)
{
	mComponents.push_back(&component);
}

void RenderService::Unregister(const ModelComponent& component)
{
	std::erase(mComponents, &component);
}

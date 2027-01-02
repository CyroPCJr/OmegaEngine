#include "Precompiled.h"
#include "RenderService.h"

#include "CameraService.h"
#include "GameObject.h"
#include "GameWorld.h"
#include "ModelComponent.h"
#include "PointLightComponent.h"
#include "SpotLightComponent.h"
#include "TransformComponent.h"

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	// Copies the lights that reach the box, and returns how many they are. If there are too many, the ones that are
	// closest to the end of their range stay out.
	template <class Light>
	int CopyClosestLights(const std::vector<Light>& lights, const AABB& box, Light (&result)[LocalLights::MAX_COUNT])
	{
		float distances[LocalLights::MAX_COUNT]{}; // zero at the light and one at the range, squared
		int count = 0;
		for (const Light& light : lights)
		{
			const Vector3 offset = light.position - box.center;
			const Vector3 outside
			{
				std::max(Abs(offset.x) - box.extend.x, 0.0f),
				std::max(Abs(offset.y) - box.extend.y, 0.0f),
				std::max(Abs(offset.z) - box.extend.z, 0.0f)
			};
			const float distance = MagnitudeSqr(outside) / (light.range * light.range);
			if (distance >= 1.0f) continue;

			int index = count;
			if (count < LocalLights::MAX_COUNT)
			{
				++count;
			}
			else
			{
				index = static_cast<int>(std::ranges::max_element(distances) - distances);
				if (distance >= distances[index]) continue;
			}
			distances[index] = distance;
			result[index] = light;
		}
		return count;
	}

	bool IsBlack(const Color& diffuse, const Color& specular)
	{
		return std::max({ diffuse.x, diffuse.y, diffuse.z, specular.x, specular.y, specular.z }) <= 0.0f;
	}
}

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
	mDepthVertexShader.Initialize("../../Assets/Shaders/DepthMap.fx", "VSSkinned", BoneVertex::Format);
	mDepthPixelShader.Initialize("../../Assets/Shaders/DepthMap.fx");
	mLocalDepthPixelShader.Initialize("../../Assets/Shaders/DepthMap.fx", "PSLocal");
}

void RenderService::Terminate()
{
	OMEGAASSERT(mComponents.empty(), "[RenderService] -- There are still objects with models.");
	OMEGAASSERT(mPointLightComponents.empty() && mSpotLightComponents.empty(), "[RenderService] -- There are still objects with lights.");
	for (const auto& [fileName, model] : mModels)
	{
		model->Terminate();
	}
	mModels.clear();

	mShadowMap.Terminate();
	mShadowMapSize = 0;
	mLocalShadowAtlas.Terminate();
	mLocalShadowMapSize = 0;
	mLocalDepthPixelShader.Terminate();
	mDepthPixelShader.Terminate();
	mDepthVertexShader.Terminate();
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
	mShadowDrawnCount = 0;
	mLocalShadowMaps.clear();
	mLocalShadowDraws.clear();
	if (mComponents.empty()) return;

	const auto* cameraService = GetWorld().GetService<CameraService>();
	OMEGAASSERT(cameraService != nullptr, "[RenderService] -- The world needs a CameraService.");
	if (cameraService == nullptr) return;

	const Camera& camera = cameraService->GetActiveCamera();
	const Matrix4 viewProjection = camera.GetViewMatrix() * camera.GetPerspectiveMatrix();
	const Frustum frustum = Frustum::FromViewProjection(viewProjection);

	CollectItems(frustum);
	if (mDrawnCount == 0) return;

	CollectLights(frustum);
	SettingsData settings = DrawShadowMap(camera);
	settings.localShadowBias = mShadowSettings.bias;
	DrawLocalShadowMaps(camera, frustum);

	mVertexShader.Bind();
	mPixelShader.Bind();
	mSampler.BindVS();
	mSampler.BindPS();
	mTransformBuffer.BindVS(0);
	mLightBuffer.Update(mDirectionalLight);
	mLightBuffer.BindVS(1);
	mLightBuffer.BindPS(1);
	mLocalLightBuffer.BindPS(6);
	mMaterialBuffer.BindVS(2);
	mMaterialBuffer.BindPS(2);
	mSettingsBuffer.Update(settings);
	mSettingsBuffer.BindVS(3);
	mSettingsBuffer.BindPS(3);
	mShadowBuffer.BindVS(4);
	if (settings.useShadow != 0)
	{
		mShadowMap.BindPS(5);
	}
	if (!mLocalShadowMaps.empty())
	{
		mLocalShadowAtlas.BindPS(6);
	}

	for (const DrawItem& item : mItems)
	{
		if (!item.visible) continue;

		mTransformBuffer.Update({ Transpose(item.world), Transpose(item.world * viewProjection), camera.GetPosition() });
		mMaterialBuffer.Update(item.component->material);
		if (settings.useShadow != 0)
		{
			mShadowBuffer.Update(Transpose(item.world * mShadowViewProjection));
		}

		LocalLights lights;
		lights.pointLightCount = CopyClosestLights(mPointLights, item.box, lights.pointLights);
		lights.spotLightCount = CopyClosestLights(mSpotLights, item.box, lights.spotLights);
		mLocalLightBuffer.Update(lights);

		item.component->BindBones();
		item.component->GetModel()->Draw();
	}

	if (settings.useShadow != 0)
	{
		mShadowMap.UnBindPS(5); // the next Render draws to it
	}
	if (!mLocalShadowMaps.empty())
	{
		mLocalShadowAtlas.UnBindPS(6);
	}
}

void RenderService::CollectItems(const Frustum& frustum)
{
	mItems.clear();
	for (const ModelComponent* component : mComponents)
	{
		const auto box = component->GetBox();
		if (!box) continue;

		DrawItem& item = mItems.emplace_back();
		item.component = component;
		item.world = component->mTransform->GetWorldMatrix();
		item.box = TransformBox(*box, item.world);
		item.visible = Intersect(frustum, item.box);
		if (item.visible)
		{
			++mDrawnCount;
			UpdateBones(item);
		}
	}
}

void RenderService::UpdateBones(DrawItem& item)
{
	if (!item.hasBones)
	{
		item.component->UpdateBones();
		item.hasBones = true;
	}
}

void RenderService::CollectLights(const Frustum& frustum)
{
	const auto add = [&frustum](auto& lights, const auto& light)
	{
		if (light.range > 0.0f && Intersect(frustum, Sphere(light.position, light.range)))
		{
			lights.push_back(light);
		}
	};

	mPointLights.clear();
	for (int i = 0; i < mLocalLights.pointLightCount; ++i)
	{
		add(mPointLights, mLocalLights.pointLights[i]);
	}
	for (const PointLightComponent* component : mPointLightComponents)
	{
		if (component->enabled)
		{
			add(mPointLights, component->GetLight());
		}
	}

	mSpotLights.clear();
	for (int i = 0; i < mLocalLights.spotLightCount; ++i)
	{
		add(mSpotLights, mLocalLights.spotLights[i]);
	}
	for (const SpotLightComponent* component : mSpotLightComponents)
	{
		if (component->enabled)
		{
			add(mSpotLights, component->GetLight());
		}
	}
}

RenderService::SettingsData RenderService::DrawShadowMap(const Camera& camera)
{
	const bool hasLight = !IsBlack(mDirectionalLight.diffuse, mDirectionalLight.specular) && MagnitudeSqr(mDirectionalLight.direction) > 0.0f;
	if (!mShadowSettings.enabled || !hasLight || mShadowSettings.distance <= 0.0f || mShadowSettings.mapSize == 0) return {};

	ShadowCamera shadowCamera(camera, mDirectionalLight.direction, mShadowSettings.distance, mShadowSettings.mapSize);
	for (DrawItem& item : mItems)
	{
		item.castsShadow = item.component->castShadow && shadowCamera.AddCaster(item.box);
		if (item.castsShadow)
		{
			++mShadowDrawnCount;
			UpdateBones(item);
		}
	}
	if (mShadowDrawnCount == 0) return {};
	if (!InitializeShadowMap())
	{
		mShadowDrawnCount = 0;
		return {};
	}

	mShadowViewProjection = shadowCamera.GetViewProjection();
	mDepthVertexShader.Bind();
	mDepthPixelShader.Bind();
	mShadowBuffer.BindVS(0);
	mShadowMap.BeginRender(Colors::Black); // the farthest depth
	for (const DrawItem& item : mItems)
	{
		if (!item.castsShadow) continue;

		mShadowBuffer.Update(Transpose(item.world * mShadowViewProjection));
		item.component->BindBones();
		for (const MeshBuffer& meshBuffer : item.component->GetModel()->meshBuffers)
		{
			meshBuffer.Draw();
		}
	}
	mShadowMap.EndRender();

	SettingsData settings;
	settings.useShadow = 1;
	settings.depthBias = shadowCamera.GetDepth(mShadowSettings.bias * shadowCamera.GetPixelSize());
	return settings;
}

bool RenderService::InitializeShadowMap()
{
	if (mShadowMapSize == mShadowSettings.mapSize) return true;

	mShadowMapSize = 0;
	if (!mShadowMap.Initialize(mShadowSettings.mapSize, mShadowSettings.mapSize, RenderTarget::Format::R_S32))
	{
		LOG("[RenderService] -- The shadows are off, because the depth map of %u pixels failed.", mShadowSettings.mapSize);
		mShadowSettings.enabled = false; // to not try again in every frame
		return false;
	}
	mShadowMapSize = mShadowSettings.mapSize;
	return true;
}

void RenderService::DrawLocalShadowMaps(const Camera& camera, const Frustum& frustum)
{
	if (!mShadowSettings.enabled || mShadowSettings.localMapSize == 0) return;

	PlanLocalShadowMaps(camera, frustum);
	if (mLocalShadowMaps.empty()) return;

	mDepthVertexShader.Bind();
	mLocalDepthPixelShader.Bind();
	mShadowBuffer.BindVS(0);
	mLocalShadowAtlas.BeginRender(Colors::Black); // the end of the range
	size_t map = mLocalShadowMaps.size();
	for (const LocalShadowDraw& draw : mLocalShadowDraws)
	{
		if (draw.map != map)
		{
			map = draw.map;
			const uint32_t size = mLocalShadowMapSize;
			const uint32_t index = static_cast<uint32_t>(map);
			mLocalShadowAtlas.SetViewport(index % LocalLights::SHADOW_ATLAS_SIDE * size, index / LocalLights::SHADOW_ATLAS_SIDE * size, size, size);
		}
		mShadowBuffer.Update(Transpose(draw.item->world * mLocalShadowMaps[map]));
		draw.item->component->BindBones();
		for (const MeshBuffer& meshBuffer : draw.item->component->GetModel()->meshBuffers)
		{
			meshBuffer.Draw();
		}
	}
	mLocalShadowAtlas.EndRender();
}

void RenderService::PlanLocalShadowMaps(const Camera& camera, const Frustum& frustum)
{
	const auto getDistance = [&camera](const auto& light) { return Distance(light.position, camera.GetPosition()) - light.range; };
	mLocalShadowLights.clear();
	for (PointLight& light : mPointLights)
	{
		light.shadowMaps = 0;
		if (light.castShadow && !IsBlack(light.diffuse, light.specular))
		{
			mLocalShadowLights.push_back({ &light, nullptr, getDistance(light) });
		}
	}
	for (SpotLight& light : mSpotLights)
	{
		light.shadowMap = 0;
		if (light.castShadow && !IsBlack(light.diffuse, light.specular) && MagnitudeSqr(light.direction) > 0.0f
			&& light.outerAngle > 0.0f && light.outerAngle <= LocalShadowCamera::MAX_SPOT_ANGLE)
		{
			mLocalShadowLights.push_back({ nullptr, &light, getDistance(light) });
		}
	}
	if (mLocalShadowLights.empty() || !InitializeLocalShadowMaps()) return;

	std::ranges::sort(mLocalShadowLights, {}, &LocalShadowLight::distance);
	for (const LocalShadowLight& light : mLocalShadowLights)
	{
		const size_t mapCount = mLocalShadowMaps.size();
		const size_t drawCount = mLocalShadowDraws.size();
		uint32_t maps = 0;
		if (light.spot != nullptr)
		{
			maps = AddLocalShadowMap(LocalShadowCamera(*light.spot, mLocalShadowMapSize), frustum);
		}
		else
		{
			for (int face = 0; face < LocalShadowCamera::FACE_COUNT; ++face)
			{
				maps |= AddLocalShadowMap(LocalShadowCamera(*light.point, face, mLocalShadowMapSize), frustum)
					<< (static_cast<uint32_t>(face) * LocalLights::SHADOW_MAP_BITS);
			}
		}

		// Half of the shadows of a light would look worse than none
		if (mLocalShadowMaps.size() > LocalLights::MAX_SHADOW_MAPS)
		{
			mLocalShadowMaps.resize(mapCount);
			mLocalShadowDraws.resize(drawCount);
			continue;
		}
		if (light.spot != nullptr)
		{
			light.spot->shadowMap = maps;
		}
		else
		{
			light.point->shadowMaps = maps;
		}
	}
}

uint32_t RenderService::AddLocalShadowMap(const LocalShadowCamera& shadowCamera, const Frustum& frustum)
{
	// The shadows stay inside of what the light sees
	if (!Intersect(frustum, shadowCamera.GetBox())) return 0;

	const Matrix4 viewProjection = shadowCamera.GetViewProjection();
	const Frustum lightFrustum = Frustum::FromViewProjection(viewProjection);
	const size_t map = mLocalShadowMaps.size();
	const size_t drawCount = mLocalShadowDraws.size();
	for (DrawItem& item : mItems)
	{
		if (item.component->castShadow && Intersect(lightFrustum, item.box))
		{
			UpdateBones(item);
			mLocalShadowDraws.push_back({ &item, map });
		}
	}
	if (mLocalShadowDraws.size() == drawCount) return 0;

	mLocalShadowMaps.push_back(viewProjection);
	return static_cast<uint32_t>(map + 1);
}

bool RenderService::InitializeLocalShadowMaps()
{
	const uint32_t size = std::max(mShadowSettings.localMapSize, 16u);
	if (mLocalShadowMapSize == size) return true;

	mLocalShadowMapSize = 0;
	const uint32_t atlasSize = size * LocalLights::SHADOW_ATLAS_SIDE;
	if (!mLocalShadowAtlas.Initialize(atlasSize, atlasSize, RenderTarget::Format::R_S32))
	{
		LOG("[RenderService] -- The shadows of the point and spot lights are off, because the depth maps of %u pixels failed.", size);
		mShadowSettings.localMapSize = 0; // to not try again in every frame
		return false;
	}
	mLocalShadowMapSize = size;
	return true;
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

void RenderService::Register(const PointLightComponent& component)
{
	mPointLightComponents.push_back(&component);
}

void RenderService::Unregister(const PointLightComponent& component)
{
	std::erase(mPointLightComponents, &component);
}

void RenderService::Register(const SpotLightComponent& component)
{
	mSpotLightComponents.push_back(&component);
}

void RenderService::Unregister(const SpotLightComponent& component)
{
	std::erase(mSpotLightComponents, &component);
}

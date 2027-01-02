#pragma once

#include "Service.h"

namespace Omega
{
	class ModelComponent;
	class PointLightComponent;
	class SpotLightComponent;

	// Draws the objects that have a ModelComponent, as the active camera of the CameraService sees them.
	// It skips the ones that are outside of the view. The directional light makes shadows. The objects with a
	// PointLightComponent or a SpotLightComponent light the others, and make shadows when castShadow is on.
	class RenderService final : public Service
	{
	public:
		META_DERIVED_DECLARE

		struct ShadowSettings
		{
			bool enabled = true; // for all the lights
			float distance = 60.0f; // from the camera, for the directional light. A shorter one makes sharper shadows, and zero turns them off.
			uint32_t mapSize = 2048; // in pixels. A larger one makes sharper shadows, but costs more.
			float bias = 2.0f; // in pixels of the map. Too little makes stripes, and too much separates the shadow from the object.
			// The same for each map of the other lights, with at least 16 pixels. A spot light uses one map, and a point light
			// uses one for each side with an object that casts a shadow. There are LocalLights::MAX_SHADOW_MAPS of them, which
			// go to the lights that are closest to the camera. The ones without enough maps shine through the objects.
			uint32_t localMapSize = 512;
		};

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
		void SetShadowSettings(const ShadowSettings& settings) noexcept { mShadowSettings = settings; }
		const ShadowSettings& GetShadowSettings() const noexcept { return mShadowSettings; }

		// Point and spot lights that do not follow an object, in world space. They stay until they are changed or cleared.
		// Together with the components, there is no limit of lights in the world, but each object receives only the closest
		// LocalLights::MAX_COUNT of each type.
		Graphics::LocalLights& GetLocalLights() noexcept { return mLocalLights; }

		// How many objects the last Render drew
		size_t GetDrawnCount() const noexcept { return mDrawnCount; }
		// How many objects the last Render drew in the depth map of the shadows, in view or not
		size_t GetShadowDrawnCount() const noexcept { return mShadowDrawnCount; }
		// The same for the maps of the point and spot lights. An object counts once in each map that has it.
		size_t GetLocalShadowDrawnCount() const noexcept { return mLocalShadowDraws.size(); }
		size_t GetLocalShadowMapCount() const noexcept { return mLocalShadowMaps.size(); }

	private:
		friend class ModelComponent;
		void Register(const ModelComponent& component);
		void Unregister(const ModelComponent& component);

		friend class PointLightComponent;
		void Register(const PointLightComponent& component);
		void Unregister(const PointLightComponent& component);

		friend class SpotLightComponent;
		void Register(const SpotLightComponent& component);
		void Unregister(const SpotLightComponent& component);

		// An object in the current Render
		struct DrawItem
		{
			const ModelComponent* component = nullptr;
			Math::Matrix4 world;
			Math::AABB box; // in world space
			bool visible = false;
			bool castsShadow = false; // of the directional light
			bool hasBones = false; // the GPU has the current pose
		};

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
			float localShadowBias = 0.0f;
		};

		// A point or spot light that wants shadows. Only one of the two is there.
		struct LocalShadowLight
		{
			Graphics::PointLight* point = nullptr;
			Graphics::SpotLight* spot = nullptr;
			float distance = 0.0f; // from the camera to where the light ends
		};

		struct LocalShadowDraw
		{
			const DrawItem* item = nullptr;
			size_t map = 0;
		};

		void CollectItems(const Math::Frustum& frustum);
		void CollectLights(const Math::Frustum& frustum);
		// Returns the settings for the other shader, with the shadows turned off if there are none
		SettingsData DrawShadowMap(const Graphics::Camera& camera);
		bool InitializeShadowMap();
		static void UpdateBones(DrawItem& item);

		void DrawLocalShadowMaps(const Graphics::Camera& camera, const Math::Frustum& frustum);
		// Chooses which objects go in which maps, and gives the numbers of the maps to the lights
		void PlanLocalShadowMaps(const Graphics::Camera& camera, const Math::Frustum& frustum);
		// Returns the number of the new map, or zero if it would be empty. It can go over the limit.
		uint32_t AddLocalShadowMap(const Graphics::LocalShadowCamera& shadowCamera, const Math::Frustum& frustum);
		bool InitializeLocalShadowMaps();

		Graphics::VertexShader mVertexShader;
		Graphics::PixelShader mPixelShader;
		Graphics::Sampler mSampler;
		Graphics::TypedConstantBuffer<TransformData> mTransformBuffer;
		Graphics::TypedConstantBuffer<Graphics::DirectionalLight> mLightBuffer;
		Graphics::TypedConstantBuffer<Graphics::LocalLights> mLocalLightBuffer;
		Graphics::TypedConstantBuffer<Graphics::Material> mMaterialBuffer;
		Graphics::TypedConstantBuffer<SettingsData> mSettingsBuffer;
		Graphics::TypedConstantBuffer<Math::Matrix4> mShadowBuffer;

		ShadowSettings mShadowSettings;
		Graphics::RenderTarget mShadowMap;
		uint32_t mShadowMapSize = 0; // zero until something needs it
		Graphics::VertexShader mDepthVertexShader;
		Graphics::PixelShader mDepthPixelShader;
		Math::Matrix4 mShadowViewProjection;
		Graphics::RenderTarget mLocalShadowAtlas;
		uint32_t mLocalShadowMapSize = 0; // zero until something needs it
		Graphics::PixelShader mLocalDepthPixelShader;

		Graphics::DirectionalLight mDirectionalLight
		{
			{ 0.577f, -0.577f, 0.577f }, 0.0f,
			{ 0.4f, 0.4f, 0.4f, 1.0f }, { 0.75f, 0.75f, 0.75f, 1.0f }, { 0.3f, 0.3f, 0.3f, 1.0f }
		};

		Graphics::LocalLights mLocalLights;

		std::map<std::filesystem::path, std::unique_ptr<Graphics::Model>> mModels;
		std::vector<const ModelComponent*> mComponents;
		std::vector<const PointLightComponent*> mPointLightComponents;
		std::vector<const SpotLightComponent*> mSpotLightComponents;

		// Only for the current Render. They stay here to not allocate memory in each frame.
		std::vector<DrawItem> mItems;
		std::vector<Graphics::PointLight> mPointLights;
		std::vector<Graphics::SpotLight> mSpotLights;
		std::vector<LocalShadowLight> mLocalShadowLights;
		std::vector<Math::Matrix4> mLocalShadowMaps; // the matrix of each one
		std::vector<LocalShadowDraw> mLocalShadowDraws; // in the order of the maps
		size_t mDrawnCount = 0;
		size_t mShadowDrawnCount = 0;
	};
}

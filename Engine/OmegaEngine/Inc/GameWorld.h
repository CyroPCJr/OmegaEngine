#pragma once

#include "GameObjectFactory.h"
#include "Service.h"

#include <concepts>
#include <functional>

namespace Omega
{
	class GameWorld final
	{
	public:
		GameWorld() = default;
		GameWorld(const GameWorld&) = delete;
		GameWorld& operator=(const GameWorld&) = delete;

		void Initialize(size_t capacity);
		void Terminate();

		template <class ServiceType>
		ServiceType* AddService()
		{
			static_assert(std::is_base_of_v<Service, ServiceType>,
				"[GameWorld] -- 'Service Type' must be derived from type 'service'.");
			OMEGAASSERT(!mInitialized, "[GameWorld] -- Cannot add service after world has already initialized.");
			auto& newService = mServices.emplace_back(std::make_unique<ServiceType>());
			newService->mWorld = this;
			return dynamic_cast<ServiceType*>(newService.get());
		}

		template <class ServiceType>
		const ServiceType* GetService() const
		{
			for (const auto& service : mServices)
			{
				if (service->GetMetaClass() == ServiceType::StaticGetMetaClass())
				{
					return static_cast<const ServiceType*>(service.get());
				}
			}
			return nullptr;
		}

		template <class ServiceType>
		ServiceType* GetService()
		{
			auto constMe = static_cast<const GameWorld*>(this);
			return const_cast<ServiceType*>(constMe->GetService<ServiceType>());
		}

		void Create(std::initializer_list<std::filesystem::path> listTemplateFiles, std::string_view name);
		GameObjectHandle Create(const std::filesystem::path& templateFileName, std::string_view name);
		// Creates an object without a template. The setup receives the object before it is initialized, to add its components.
		template <std::invocable<GameObject&> SetupFunc>
		GameObjectHandle Create(std::string_view name, SetupFunc&& setup)
		{
			GameObject* gameObject = AddGameObject(mGameObjectAllocator->New(), name);
			if (gameObject == nullptr)
			{
				LOG("[GameWorld] -- No space for the game object %s.", std::string(name).c_str());
				return GameObjectHandle();
			}
			std::invoke(std::forward<SetupFunc>(setup), *gameObject);
			gameObject->Initialize();
			return gameObject->GetHandle();
		}

		GameObjectHandle Find(std::string_view name);
		void Destroy(GameObjectHandle handle); // and its children

		void Update(float deltaTime);
		void Render();
		void DebugUI();

	private:
		GameObject* AddGameObject(GameObject* gameObject, std::string_view name);
		void DestroyInternal(GameObject* gameObject);
		void ProcessDestroyList();

		using Services = std::vector<std::unique_ptr<Service>>;
		using GameObjectList = std::vector<GameObject*>;

		Services mServices;
		GameObjectList mUpdateList;
		GameObjectList mDestroyList;

		std::unique_ptr<GameObjectAllocator> mGameObjectAllocator;
		std::unique_ptr<GameObjectHandlePool> mGameObjectHandlePool;
		bool mInitialized = false;
		bool mUpdating = false;
	};

}
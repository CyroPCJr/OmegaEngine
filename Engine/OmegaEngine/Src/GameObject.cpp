#include "Precompiled.h"
#include "GameObject.h"

#include "Component.h"

using namespace Omega;

META_CLASS_BEGIN(GameObject)
	META_NO_FIELD
META_CLASS_END

void GameObject::Initialize()
{
	OMEGAASSERT(!mInitialized, "[GameObject] -- Game object already initialized!");
	for (const auto& component : mComponents)
	{
		component->Initialize();
	}
	mInitialized = true;
}

void GameObject::Terminate()
{
	for (const auto& component : mComponents)
	{
		component->Terminate();
	}
}

void GameObject::Update(float deltaTime) 
{
	for (const auto& component : mComponents)
	{
		component->Update(deltaTime);
	}
}

void GameObject::Render() 
{
	for (const auto& component : mComponents)
	{
		component->Render();
	}
}

void GameObject::DebugUI() 
{
	for (const auto& component : mComponents)
	{
		component->DebugUI();
	}
}

bool GameObject::SetParent(GameObjectHandle parent)
{
	OMEGAASSERT(mHandle.IsValid(), "[GameObject] -- Only the objects of a world can have a parent.");
	for (const GameObject* ancestor = parent.Get(); ancestor != nullptr; ancestor = ancestor->mParent.Get())
	{
		if (ancestor == this) return false;
	}

	if (GameObject* oldParent = mParent.Get())
	{
		std::erase(oldParent->mChildren, mHandle);
	}
	mParent.Invalidate();
	if (GameObject* newParent = parent.Get())
	{
		mParent = parent;
		newParent->mChildren.push_back(mHandle);
	}
	return true;
}

Component* GameObject::AddComponent(const Core::Meta::MetaClass* metaClass)
{
	Component* newComponent = static_cast<Component*>(metaClass->Create());
	newComponent->mOwner = this;
	mComponents.push_back(std::unique_ptr<Component>(newComponent));
	return mComponents.back().get();
}

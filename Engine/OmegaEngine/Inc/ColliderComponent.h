#pragma once

#include "Component.h"

namespace Omega
{
	class TransformComponent;

	class ColliderComponent final : public Component
	{
	public:
		META_DERIVED_DECLARE

		void Initialize() override;
		void Terminate() override;

		void Update(float deltaTime) override;
		void Render() override;
		void DebugUI() override;

		void EnableDebugUI(bool isActivated) noexcept { mIsDebugActivated = isActivated; }

		// They are in the space of the world, and follow the transform of the object
		Math::AABB GetAABB() const; // the smallest one around the box
		Math::OBB GetOBB() const;
		Math::Sphere GetSphere() const; // the largest half size of the box is the radius

		// In the space of the object
		Math::Vector3 center = Math::Vector3::Zero;
		Math::Vector3 extend = Math::Vector3::One; // half of the size
	private:
		const TransformComponent* mTransformComponent = nullptr;
		bool mIsDebugActivated = false;
	};
}
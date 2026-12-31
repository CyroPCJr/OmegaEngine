#pragma once

#include "Component.h"

namespace Omega
{
	class TransformComponent final : public Component
	{
	public:
		META_DERIVED_DECLARE

			// TODO : Ver como eh q usa isso nos videos do Peter
			//SET_COMPONENT_ID(1)

		void Initialize() override;
		void Terminate() override;

		void Update(float deltaTime) override;
		void Render() override;
		void DebugUI() override;

		void EnableDebugUI(bool isActivated) noexcept { mIsDebugActivated = isActivated; }

		Math::Matrix4 GetLocalMatrix() const noexcept { return Math::Matrix4::Transform(position, rotation, scale); }

		// With the transforms of all the parents
		Math::Matrix4 GetWorldMatrix() const;
		Math::Vector3 GetWorldPosition() const { return Math::GetTranslation(GetWorldMatrix()); }
		Math::Quaternion GetWorldRotation() const;
		Math::Vector3 GetWorldScale() const; // does not include the skew that a parent with a different scale in each axis causes

		// Changes the position and the rotation to put the object there, whatever its parents are
		void SetWorldPose(const Math::Vector3& worldPosition, const Math::Quaternion& worldRotation);

		// Relative to the parent of the object, if it has one
		Math::Vector3 position = Math::Vector3::Zero;
		Math::Quaternion rotation = Math::Quaternion::Identity;
		Math::Vector3 scale = Math::Vector3::One;

	private:
		// Of the closest parent that has one
		const TransformComponent* GetParentTransform() const;

		bool mIsDebugActivated = false;
	};

}

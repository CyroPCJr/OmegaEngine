#include "Precompiled.h"
#include "ColliderComponent.h"

#include "GameObject.h"
#include "TransformComponent.h"

#include <cmath>

using namespace Omega;
using namespace Omega::Graphics;

META_DERIVED_BEGIN(ColliderComponent, Component)
META_FIELD_BEGIN
META_FIELD(center, "Center")
META_FIELD(extend, "Extend")
META_FIELD_END
META_CLASS_END

void Omega::ColliderComponent::Initialize()
{
	OMEGAASSERT(GetOwner().GetComponent<TransformComponent>() != nullptr, "[ColliderComponent] -- The object needs a TransformComponent.");
}

void ColliderComponent::Terminate()
{
}

void ColliderComponent::Update([[maybe_unused]] float deltaTime)
{
}

void ColliderComponent::Render()
{
	//SimpleDraw::AddAABB(mAABB, Colors::Blue);
}

void ColliderComponent::DebugUI()
{
	/*if (mIsDebugActivated)
	{
		ImGui::Begin("Transform", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
		ImGui::Text("Position");
		ImGui::Text("Rotation");
		ImGui::Text("Scale");
		ImGui::End();
	}*/
	SimpleDraw::AddOBB(GetOBB(), Colors::LightGreen);
}

Math::AABB ColliderComponent::GetAABB() const
{
	const Math::OBB obb = GetOBB();
	const Math::Matrix4 axes = Math::Matrix4::RotationQuaternion(obb.rot);
	const Math::Vector3 right = Math::GetRight(axes) * obb.extend.x;
	const Math::Vector3 up = Math::GetUp(axes) * obb.extend.y;
	const Math::Vector3 forward = Math::GetForward(axes) * obb.extend.z;
	return { obb.center,
	{
		std::abs(right.x) + std::abs(up.x) + std::abs(forward.x),
		std::abs(right.y) + std::abs(up.y) + std::abs(forward.y),
		std::abs(right.z) + std::abs(up.z) + std::abs(forward.z)
	} };
}

Math::OBB ColliderComponent::GetOBB() const
{
	// Not kept from Initialize, because another component can ask for the box before that
	const auto* transform = GetOwner().GetComponent<TransformComponent>();
	if (transform == nullptr) return { Math::Quaternion::Identity, center, extend };

	const Math::Vector3 scale = transform->GetWorldScale();
	return { transform->GetWorldRotation(),
		Math::TransformCoord(center, transform->GetWorldMatrix()),
		{ extend.x * std::abs(scale.x), extend.y * std::abs(scale.y), extend.z * std::abs(scale.z) } };
}

Math::Sphere ColliderComponent::GetSphere() const
{
	const Math::OBB obb = GetOBB();
	return { obb.center, std::max({ obb.extend.x, obb.extend.y, obb.extend.z }) };
}

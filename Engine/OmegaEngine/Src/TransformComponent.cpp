#include "Precompiled.h"
#include "TransformComponent.h"

#include "GameObject.h"

using namespace Omega;
using namespace Omega::Math;
using namespace Omega::Graphics;

META_DERIVED_BEGIN(TransformComponent, Component)
	META_FIELD_BEGIN
		META_FIELD(position, "Position")
		META_FIELD(rotation, "Rotation")
		META_FIELD(scale, "Scale")
	META_FIELD_END
META_CLASS_END

void Omega::TransformComponent::Initialize()
{
}

void TransformComponent::Terminate()
{
}

void TransformComponent::Update([[maybe_unused]] float deltaTime)
{
}

Matrix4 TransformComponent::GetWorldMatrix() const
{
	Matrix4 world = GetLocalMatrix();
	for (const auto* parent = GetParentTransform(); parent != nullptr; parent = parent->GetParentTransform())
	{
		world *= parent->GetLocalMatrix();
	}
	return world;
}

Quaternion TransformComponent::GetWorldRotation() const
{
	Quaternion world = rotation;
	for (const auto* parent = GetParentTransform(); parent != nullptr; parent = parent->GetParentTransform())
	{
		world = parent->rotation * world;
	}
	return world;
}

Vector3 TransformComponent::GetWorldScale() const
{
	Vector3 world = scale;
	for (const auto* parent = GetParentTransform(); parent != nullptr; parent = parent->GetParentTransform())
	{
		world *= parent->scale;
	}
	return world;
}

void TransformComponent::SetWorldPose(const Vector3& worldPosition, const Quaternion& worldRotation)
{
	const TransformComponent* parent = GetParentTransform();
	if (parent == nullptr)
	{
		position = worldPosition;
		rotation = worldRotation;
		return;
	}

	rotation = Normalize(parent->GetWorldRotation().Conjugate() * worldRotation);
	const Matrix4 parentMatrix = parent->GetWorldMatrix();
	if (Determinant(parentMatrix) != 0.0f) // with a scale of zero, no position gets there
	{
		position = TransformCoord(worldPosition, Inverse(parentMatrix));
	}
}

const TransformComponent* TransformComponent::GetParentTransform() const
{
	for (const GameObject* parent = GetOwner().GetParent().Get(); parent != nullptr; parent = parent->GetParent().Get())
	{
		if (const auto* transform = parent->GetComponent<TransformComponent>())
		{
			return transform;
		}
	}
	return nullptr;
}

void TransformComponent::Render()
{
}

void TransformComponent::DebugUI()
{
	/*if (mIsDebugActivated)
	{
		ImGui::Begin("Transform", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
		ImGui::Text("Position");
		ImGui::Text("Rotation");
		ImGui::Text("Scale");
		ImGui::End();
	}*/
	SimpleDraw::AddTransform(GetWorldMatrix());
}
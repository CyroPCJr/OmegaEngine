#include "PlayerComponent.h"

using namespace NightDance;
using namespace Omega;
using namespace Omega::Input;
using namespace Omega::Math;

namespace
{
	constexpr float ACCELERATION = 26.0f;
	constexpr float MAX_SPEED = 9.0f;
	constexpr float BRAKE = 2.5f; // part of the speed that it loses in each second without a direction
	constexpr float JUMP_SPEED = 10.0f; // enough to pass over a crate
	constexpr float SAFE_TIME = 2.5f; // in seconds
}

META_DERIVED_BEGIN(PlayerComponent, Component)
	META_NO_FIELD
META_CLASS_END

void PlayerComponent::Initialize()
{
	// After the RigidBodyComponent, because the components are initialized in the order that the object received them
	mTransform = GetOwner().GetComponent<TransformComponent>();
	mBody = GetOwner().GetComponent<RigidBodyComponent>()->GetRigidBody();
	mStart = mTransform->position;
	mSafeTime = SAFE_TIME;
}

void PlayerComponent::Update(float deltaTime)
{
	mSafeTime = std::max(mSafeTime - deltaTime, 0.0f);

	const auto& input = InputSystem::Get()->get();
	Vector3 direction;
	if (canMove)
	{
		direction = { actions->GetValue(input, "MoveX"), 0.0f, actions->GetValue(input, "MoveZ") };
	}
	if (const float length = Magnitude(direction); length > 1.0f)
	{
		direction /= length;
	}

	Vector3& velocity = mBody->linearVelocity;
	Vector3 flat{ velocity.x, 0.0f, velocity.z };
	if (direction == Vector3::Zero)
	{
		flat *= std::max(1.0f - (BRAKE * deltaTime), 0.0f);
	}
	else
	{
		flat += direction * (ACCELERATION * deltaTime);
		if (const float speed = Magnitude(flat); speed > MAX_SPEED)
		{
			flat *= MAX_SPEED / speed;
		}
	}
	velocity = { flat.x, velocity.y, flat.z };

	if (canMove && actions->IsPressed(input, "Jump") && IsOnGround())
	{
		velocity.y = JUMP_SPEED;
		auto& audio = Audio::AudioSystem::Get()->get();
		audio.Play(audio.LoadSound("../../Assets/Sounds/Jump.wav"), { .volume = 0.5f });
	}
}

void PlayerComponent::Respawn()
{
	// The body follows the transform
	mTransform->position = mStart;
	mBody->linearVelocity = Vector3::Zero;
	mBody->angularVelocity = Vector3::Zero;
	mSafeTime = SAFE_TIME;
}

bool PlayerComponent::IsOnGround() const
{
	constexpr float REACH = 0.1f;
	if (mTransform->position.y < RADIUS + REACH) return true;

	// A smaller sphere, to not find the crates at the sides
	const Sphere feet(mTransform->position - Vector3(0.0f, (RADIUS * 0.3f) + REACH, 0.0f), RADIUS * 0.7f);
	return std::ranges::any_of(*crates, [&feet](const GameObjectHandle& crate)
	{
		return Intersect(feet, crate->GetComponent<ColliderComponent>()->GetOBB());
	});
}

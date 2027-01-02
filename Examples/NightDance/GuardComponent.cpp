#include "GuardComponent.h"

#include "Level.h"
#include "PlayerComponent.h"

using namespace NightDance;
using namespace Omega;
using namespace Omega::AI;
using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	constexpr float PATROL_SPEED = 3.5f;
	constexpr float SEARCH_SPEED = 5.0f;
	constexpr float CHASE_SPEED = 7.5f; // the player is a little faster
	constexpr float ACCELERATION = 4.0f; // part of the steering that it follows in each second
	constexpr float TURN_RATE = 6.0f; // how fast it corrects its direction
	constexpr float MAX_TURN_SPEED = 3.5f; // in radians per second

	constexpr float VIEW_DISTANCE = 15.0f;
	constexpr float VIEW_ANGLE = 28.0f * Constants::DegToRad; // from the center, the same as the light
	constexpr float HEAR_DISTANCE = 3.5f; // it notices the player this close in any direction

	constexpr float FORGET_TIME = 1.5f; // in seconds without seeing the player
	constexpr float LOOK_AROUND_TIME = 3.5f;
	constexpr float PATH_INTERVAL = 0.3f;
	constexpr int PATROL_CELLS = 6;
	constexpr float ARRIVE_DISTANCE = 0.6f;

	constexpr uint32_t GUARD_TYPE = 0;
}

META_DERIVED_BEGIN(GuardComponent, Component)
	META_NO_FIELD
META_CLASS_END

#pragma region States

struct GuardComponent::PatrolState final : State<GuardComponent>
{
	void Enter(GuardComponent& guard) override
	{
		guard.SetMode(Mode::Patrol, { 1.5f, 1.35f, 0.9f, 1.0f });
		guard.mPath.clear();
	}

	void Update(GuardComponent& guard, float deltaTime) override
	{
		if (guard.CanSeePlayer())
		{
			guard.mStates->ChangeState("Chase");
		}
		else if (!guard.FollowPath(deltaTime, PATROL_SPEED))
		{
			guard.SetPath(guard.level->GetRandomPlace(guard.mAgent->position, PATROL_CELLS));
		}
	}

	void Exit(GuardComponent&) override {}
};

struct GuardComponent::ChaseState final : State<GuardComponent>
{
	void Enter(GuardComponent& guard) override
	{
		guard.SetMode(Mode::Chase, { 2.2f, 0.25f, 0.15f, 1.0f });
		mPathTime = 0.0f;
		mForgetTime = FORGET_TIME;
	}

	void Update(GuardComponent& guard, float deltaTime) override
	{
		mForgetTime = guard.CanSeePlayer() ? FORGET_TIME : mForgetTime - deltaTime;
		if (mForgetTime <= 0.0f || guard.player->IsSafe())
		{
			guard.mStates->ChangeState("Search");
			return;
		}

		mPathTime -= deltaTime;
		if (mPathTime <= 0.0f)
		{
			mPathTime = PATH_INTERVAL;
			guard.mTarget = guard.GetPlayerPosition();
			guard.SetPath(guard.mTarget);
		}
		if (!guard.FollowPath(deltaTime, CHASE_SPEED))
		{
			// In the same cell, so there is no wall between them
			guard.mPath = { guard.GetPlayerPosition() };
		}
	}

	void Exit(GuardComponent&) override {}

private:
	float mPathTime = 0.0f;
	float mForgetTime = 0.0f;
};

struct GuardComponent::SearchState final : State<GuardComponent>
{
	void Enter(GuardComponent& guard) override
	{
		guard.SetMode(Mode::Search, { 2.0f, 0.9f, 0.1f, 1.0f });
		guard.SetPath(guard.mTarget);
		mLookTime = 0.0f;
	}

	void Update(GuardComponent& guard, float deltaTime) override
	{
		if (guard.CanSeePlayer())
		{
			guard.mStates->ChangeState("Chase");
			return;
		}
		if (guard.FollowPath(deltaTime, SEARCH_SPEED)) return;

		mLookTime += deltaTime;
		guard.mBody->angularVelocity.y = Constants::TwoPi / LOOK_AROUND_TIME;
		if (mLookTime > LOOK_AROUND_TIME)
		{
			guard.mStates->ChangeState("Patrol");
		}
	}

	void Exit(GuardComponent&) override {}

private:
	float mLookTime = 0.0f;
};

struct GuardComponent::OffState final : State<GuardComponent>
{
	void Enter(GuardComponent& guard) override
	{
		guard.SetMode(Mode::Off, Colors::Black);
		guard.Stop();
		guard.mEngine->Stop(1.0f);
	}

	void Update(GuardComponent&, float) override {}
	void Exit(GuardComponent&) override {}
};

#pragma endregion

void GuardComponent::Initialize()
{
	mTransform = GetOwner().GetComponent<TransformComponent>();
	mBody = GetOwner().GetComponent<RigidBodyComponent>()->GetRigidBody();
	mEngine = GetOwner().GetComponent<AudioSourceComponent>();

	auto* spot = light->GetComponent<SpotLightComponent>();
	spot->range = VIEW_DISTANCE * 1.4f; // the light is weak near its end
	spot->outerDegrees = VIEW_ANGLE * Constants::RadToDeg;
	spot->innerDegrees = spot->outerDegrees * 0.7f;

	mAgent.emplace(*aiWorld, GUARD_TYPE);
	mAgent->position = { mTransform->position.x, mTransform->position.z };
	mSteering.emplace(*mAgent);
	mSteering->AddBehavior<SeekBehaviour>("Seek")->SetActive(true);

	mStates.emplace(*this);
	mStates->AddState<PatrolState>("Patrol");
	mStates->AddState<ChaseState>("Chase");
	mStates->AddState<SearchState>("Search");
	mStates->AddState<OffState>("Off");
	mStates->ChangeState("Patrol"); // AddState does not enter the first one
}

void GuardComponent::Terminate()
{
	mStates.reset();
	mSteering.reset();
	mAgent.reset();
}

void GuardComponent::Update(float deltaTime)
{
	// The physics moved the tank
	const Vector3 forward = TransformNormal(Vector3::ZAxis, Matrix4::RotationQuaternion(mTransform->rotation));
	mAgent->position = { mTransform->position.x, mTransform->position.z };
	mAgent->heading = Normalize(Vector2(forward.x, forward.z));

	mStates->Update(deltaTime);

	// The engine gets higher with the speed
	const float speed = Magnitude(mAgent->velocity) / CHASE_SPEED;
	Audio::AudioSystem::Get()->get().SetPitch(mEngine->GetVoice(), 0.7f + (0.6f * speed));
}

void GuardComponent::Hear(const Vector2& position)
{
	if (mMode != Mode::Patrol && mMode != Mode::Search) return;

	mTarget = position;
	mStates->ChangeState("Search");
}

void GuardComponent::TurnOff()
{
	mStates->ChangeState("Off");
}

bool GuardComponent::Touches(const PlayerComponent& other) const
{
	constexpr float MARGIN = 0.15f;
	return Intersect(Sphere(other.GetPosition(), PlayerComponent::RADIUS + MARGIN), GetOwner().GetComponent<ColliderComponent>()->GetOBB());
}

bool GuardComponent::CanSeePlayer() const
{
	if (player->IsSafe()) return false;

	const Vector2 playerPosition = GetPlayerPosition();
	const Vector2 offset = playerPosition - mAgent->position;
	const float distance = Magnitude(offset);
	if (distance > VIEW_DISTANCE || distance <= 0.0f) return false;
	if (distance > HEAR_DISTANCE && Dot(offset / distance, mAgent->heading) < std::cos(VIEW_ANGLE)) return false;
	if (!aiWorld->HasLineOfSight(mAgent->position, playerPosition)) return false;

	const Vector3 eyes = mTransform->position;
	const Vector3 toPlayer = player->GetPosition() - eyes;
	const Ray ray{ eyes, Normalize(toPlayer) };
	return std::ranges::none_of(*crates, [&](const GameObjectHandle& crate)
	{
		float crateDistance = 0.0f;
		return Intersect(ray, crate->GetComponent<ColliderComponent>()->GetOBB(), crateDistance) && crateDistance < Magnitude(toPlayer);
	});
}

Vector2 GuardComponent::GetPlayerPosition() const
{
	return { player->GetPosition().x, player->GetPosition().z };
}

void GuardComponent::SetPath(const Vector2& target)
{
	std::vector<Vector2> others;
	for (const GameObjectHandle& guard : *guards)
	{
		if (guard.Get() != &GetOwner()) others.push_back(guard->GetComponent<GuardComponent>()->GetPosition());
	}
	mPath = level->FindPath(mAgent->position, target, others);
	std::ranges::reverse(mPath);
}

bool GuardComponent::FollowPath(float deltaTime, float maxSpeed)
{
	while (!mPath.empty() && Distance(mPath.back(), mAgent->position) < ARRIVE_DISTANCE)
	{
		mPath.pop_back();
	}
	if (mPath.empty())
	{
		Stop();
		return false;
	}

	mAgent->destination = mPath.back();
	mAgent->maxSpeed = maxSpeed;
	mAgent->velocity += mSteering->Calculate() * std::min(ACCELERATION * deltaTime, 1.0f);

	// It slows down to turn
	const Vector2 direction = Normalize(mAgent->destination - mAgent->position);
	Turn(direction);
	const float alignment = std::max(Dot(direction, mAgent->heading), 0.0f);
	const Vector2 velocity = mAgent->velocity * (alignment * alignment);
	mBody->linearVelocity = { velocity.x, 0.0f, velocity.y };

	if (IsBehindAnother())
	{
		mAgent->velocity = Vector2::Zero;
		mBody->linearVelocity = Vector3::Zero;
	}
	return true;
}

bool GuardComponent::IsBehindAnother() const
{
	constexpr float WAIT_DISTANCE = 4.5f;
	constexpr float MIN_COSINE = 0.5f; // with less than this, two guards could wait for each other
	return std::ranges::any_of(*guards, [this](const GameObjectHandle& object)
	{
		if (object.Get() == &GetOwner()) return false;

		const Agent& other = *object->GetComponent<GuardComponent>()->mAgent;
		const Vector2 offset = other.position - mAgent->position;
		const float distance = Magnitude(offset);
		return distance < WAIT_DISTANCE && Dot(offset, mAgent->heading) > distance * MIN_COSINE && Dot(other.heading, mAgent->heading) > MIN_COSINE;
	});
}

void GuardComponent::Stop()
{
	mAgent->velocity = Vector2::Zero;
	mBody->linearVelocity = Vector3::Zero;
	mBody->angularVelocity = Vector3::Zero;
}

void GuardComponent::Turn(const Vector2& direction)
{
	const Vector2& heading = mAgent->heading;
	const float angle = std::atan2((direction.x * heading.y) - (direction.y * heading.x), Dot(direction, heading));
	mBody->angularVelocity = { 0.0f, Clamp(angle * TURN_RATE, -MAX_TURN_SPEED, MAX_TURN_SPEED), 0.0f };
}

void GuardComponent::SetMode(Mode mode, const Color& color)
{
	mMode = mode;
	auto* spot = light->GetComponent<SpotLightComponent>();
	spot->diffuse = color;
	spot->enabled = mode != Mode::Off;
}

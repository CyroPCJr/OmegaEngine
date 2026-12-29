#include "Carrier.h"
#include "UnitTypes.h"

using namespace Omega::Graphics;
using namespace Omega::Math;
using namespace Omega::Input;
using namespace Omega::AI;

using namespace HelloPerception;

Carrier::Carrier(AIWorld& world)
	: Agent(world, UnitTypes::Carrier)
{
	mSteeringModule = std::make_unique<SteeringModule>(*this);
}

void Carrier::Load()
{
	// Load images
	for (size_t i = 0; i < mTexturesIds.size(); ++i)
	{
		const std::string name = std::format("Sprites/carrier_{:02}.png", i + 1);
		mTexturesIds[i] = RendererManager::Get()->get().LoadTexture(name);
	}

	// Initial settings
	position = world.GetSettings().worldSize * 0.5f;
	// Carrier max speed
	maxSpeed = 200.0f;

	// Steerin Behaviours
	mSteeringModule->AddBehavior<SeekBehaviour>("Seek")->SetActive(true);
	mSteeringModule->AddBehavior<ArriveBehaviour>("Arrive")->SetActive(false);
	mSteeringModule->AddBehavior<ObstacleAvoidance>("AvoidanceObstacle")->SetActive(false);

	auto Calculator = [](const Agent& agent, MemoryRecord& m)
		{
			float dist = 0.0f;
			for (size_t i = 0; i < m.properties.size(); ++i)
			{
				const Vector2 pos = std::get<Vector2>(m.properties["lastSeenPosition"]);
				dist += Distance(agent.position, pos);
			}
			if (m.importance == 0.0f)
			{
				m.importance = dist;
			}
			else
			{
				if (m.importance > dist)
				{
					m.importance -= dist;
				}
				else
				{
					m.importance += dist;
				}
			}
			return m.importance;
		};

	mPerceptionModule = std::make_unique<PerceptionModule>(*this, Calculator);
	mVisualSensor = mPerceptionModule->AddSensor<VisualSensor>("VisualSensor");
}

void Carrier::Unload()
{

}

void Carrier::Update(float deltaTime)
{
	const auto& input = InputSystem::Get()->get();
	destination = { static_cast<float>(input.GetMouseScreenX()),
				   static_cast<float>(input.GetMouseScreenY()) };

	auto force = mSteeringModule->Calculate();
	auto acceleration = (force / mass);
	velocity += acceleration * deltaTime;
	velocity = Truncate(velocity, maxSpeed);
	position += velocity * deltaTime;
	if (Magnitude(velocity) > 0.0f)
	{
		heading = Normalize(velocity);
	}

	// show debug draw
	if (mDebugShowDraw)
	{
		mSteeringModule->ShowDebugDraw();
	}

	world.WrapAround(position);
}

void Carrier::Render()
{
	const float angle = atan2(-heading.x, heading.y) + Constants::Pi;
	const size_t numFrames = mTexturesIds.size();
	const size_t index = static_cast<size_t>(angle / Constants::TwoPi * numFrames) % numFrames;
	RendererManager::Get()->get().DrawSprite(mTexturesIds[index], position);
}

void Carrier::SwitchBehaviour(const Behaviours& behaviours, bool active) const
{
	switch (behaviours)
	{
	case Carrier::Behaviours::Seek:
		mSteeringModule->GetBehavior<SeekBehaviour>("Seek")->SetActive(active);
		break;
	case Carrier::Behaviours::Arrive:
		mSteeringModule->GetBehavior<ArriveBehaviour>("Arrive")->SetActive(active);
		mSteeringModule->GetBehavior<ArriveBehaviour>("Arrive")->SetSlowRadius(mSlowRadius);
		break;
	case Carrier::Behaviours::ObstacleAvoidance:
		mSteeringModule->GetBehavior<ObstacleAvoidance>("AvoidanceObstacle")->SetActive(active);
		break;
	default:
		mSteeringModule->GetBehavior<ArriveBehaviour>("Arrive")->SetActive(active);
		break;
	}

}

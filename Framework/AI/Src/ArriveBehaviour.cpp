#include "Precompiled.h"
#include "ArriveBehaviour.h"
#include "Agent.h"

using namespace Omega::AI;
using namespace Omega::Math;
using namespace Omega::Graphics;

Vector2 ArriveBehaviour::Calculate(Agent& agent)
{
	return Arrive(agent, agent.destination);
}

Vector2 ArriveBehaviour::Arrive(const Agent& agent, const Omega::Math::Vector2& destination) const
{
	// The closer it is, the harder it brakes. Without the limit, the force would be infinite at the destination.
	constexpr float MAX_STRENGTH = 10.0f;

	const Vector2 offset = destination - agent.position;
	const float distance = Magnitude(offset);
	Vector2 desiredVelocity = Normalize(offset) * agent.maxSpeed;
	float strength = 1.0f; // outside the slowing area, the same as SeekBehaviour
	if (distance < mSlowRadius)
	{
		// Inside the slowing area
		desiredVelocity *= distance / mSlowRadius;
		strength = distance * MAX_STRENGTH > mSlowRadius ? mSlowRadius / distance : MAX_STRENGTH;
	}
	return (desiredVelocity - agent.velocity) * strength;
}

void ArriveBehaviour::ShowDebugDraw(const Agent& agent)
{
	SimpleDraw::AddScreenCircle({ agent.destination, mSlowRadius }, Colors::SlateGray);
}

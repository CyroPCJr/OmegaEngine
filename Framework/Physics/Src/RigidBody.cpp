#include "Precompiled.h"
#include "RigidBody.h"

using namespace Omega::Math;
using namespace Omega::Physics;

RigidBody RigidBody::CreateSphere(const Sphere& sphere, float mass) noexcept
{
	OMEGAASSERT(sphere.radius > 0.0f, "RigidBody -- Invalid radius: %.3f", sphere.radius);
	OMEGAASSERT(mass >= 0.0f, "RigidBody -- Invalid mass: %.3f", mass);

	RigidBody body;
	body.shape = Shape::Sphere;
	body.radius = sphere.radius;
	body.position = sphere.center;
	if (mass > 0.0f)
	{
		body.invMass = 1.0f / mass;
		body.invInertia = Vector3(2.5f / (mass * Sqr(sphere.radius)));
	}
	return body;
}

RigidBody RigidBody::CreateBox(const OBB& box, float mass) noexcept
{
	OMEGAASSERT(box.extend.x > 0.0f && box.extend.y > 0.0f && box.extend.z > 0.0f, "RigidBody -- Invalid size of the box");
	OMEGAASSERT(mass >= 0.0f, "RigidBody -- Invalid mass: %.3f", mass);

	RigidBody body;
	body.shape = Shape::Box;
	body.extend = box.extend;
	body.position = box.center;
	body.rotation = box.rot;
	if (mass > 0.0f)
	{
		const Vector3 extendSqr = box.extend * box.extend;
		body.invMass = 1.0f / mass;
		body.invInertia = Vector3(3.0f / mass) / Vector3(extendSqr.y + extendSqr.z, extendSqr.x + extendSqr.z, extendSqr.x + extendSqr.y);
	}
	return body;
}

void RigidBody::ApplyImpulse(const Vector3& impulse) noexcept
{
	linearVelocity += impulse * invMass;
}

void RigidBody::ApplyImpulse(const Vector3& impulse, const Vector3& point) noexcept
{
	linearVelocity += impulse * invMass;
	angularVelocity += ApplyInvInertia(Cross(point - position, impulse));
}

Vector3 RigidBody::GetVelocityAt(const Vector3& point) const noexcept
{
	return linearVelocity + Cross(angularVelocity, point - position);
}

Vector3 RigidBody::ApplyInvInertia(const Vector3& angularImpulse) const noexcept
{
	const Matrix4 axes = Matrix4::RotationQuaternion(rotation);
	const Vector3 right = GetRight(axes);
	const Vector3 up = GetUp(axes);
	const Vector3 forward = GetForward(axes);
	return (right * (Dot(right, angularImpulse) * invInertia.x)) +
		(up * (Dot(up, angularImpulse) * invInertia.y)) +
		(forward * (Dot(forward, angularImpulse) * invInertia.z));
}

float RigidBody::GetInvMassAt(const Vector3& point, const Vector3& direction) const noexcept
{
	const Vector3 angular = Cross(point - position, direction);
	return invMass + Dot(ApplyInvInertia(angular), angular);
}

Sphere RigidBody::GetBoundingSphere() const noexcept
{
	return { position, shape == Shape::Sphere ? radius : Magnitude(extend) };
}

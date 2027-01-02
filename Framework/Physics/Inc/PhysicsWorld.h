#pragma once
#include <Core/Inc/ObjectPool.h>
#include "Collision.h"
#include "ParticleManager.h"
#include "RigidBodySolver.h"

namespace Omega::Physics
{

	class PhysicsWorld final
	{
	public:

		struct Settings
		{
			Math::Vector3 gravity{ 0.0f, -9.8f, 0.0f };
			float timeStep = 1.0f / 60.0f;
			float drag = 0.0f;
			int iterations = 1;
			// Off by default, because it costs time and pushes apart the particles created at the same place
			bool particleCollision = false;
		};

		PhysicsWorld() noexcept = default;
		~PhysicsWorld() = default;

		PhysicsWorld(const PhysicsWorld&) = delete;
		PhysicsWorld(PhysicsWorld&&) = delete;
		PhysicsWorld& operator=(const PhysicsWorld&) = delete;
		PhysicsWorld& operator=(PhysicsWorld&&) = delete;

		void Initilize(const Settings& settings) noexcept(false);

		void Update(float deltaTime);
		void DebugDraw() const;

		// For simulation
		ParticleManager& GetParticleManager() noexcept { return mParticleManager; }

		// The body stays at the same address until RemoveRigidBody or Clear
		RigidBody& AddRigidBody(const RigidBody& body);
		void RemoveRigidBody(const RigidBody& body);
		const std::vector<std::unique_ptr<RigidBody>>& GetRigidBodies() const noexcept { return mRigidBodies; }

		// For enviroment
		void AddStaticPlane(const Math::Plane& plane);
		void AddStaticPlane(std::initializer_list<Math::Plane> planes);
		void AddStaticOBB(const Math::OBB& obb);
		void AddStaticOBB(std::initializer_list<Math::OBB> obbs);

		void Clear(bool onlyDynamic = false) noexcept(false);

	private:
		void Integrate();
		void SatisfyConstraints();
		void CollideParticles();
		void CollideWithRigidBodies();
		void CollideWithEnvironment();

		ParticleManager mParticleManager;
		Settings mSettings;
		std::vector<Math::Plane> mPlanes;
		std::vector<StaticBox> mStaticBoxes;
		std::vector<std::unique_ptr<RigidBody>> mRigidBodies;
		RigidBodySolver mRigidBodySolver;
		float mTimer = 0.0f;

		// The particles of the current step. They and the bounds are members only to reuse the memory.
		std::vector<Particle*> mParticles;
		std::vector<Math::Sphere> mBodyBounds;

		// Where each particle was before the step, because a collision changes lastPosition to set the velocity
		std::vector<Math::Vector3> mPreviousPositions;

		// The space that a particle takes on the X axis. It is a member only to reuse the memory.
		struct ParticleInterval
		{
			float min = 0.0f;
			float max = 0.0f;
			Particle* particle = nullptr;
		};
		std::vector<ParticleInterval> mParticleIntervals;
	};

}
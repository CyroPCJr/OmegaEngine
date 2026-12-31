#pragma once

#include <OmegaEngine/Inc/Omega.h>
#include <Math/Inc/RandomHelper.h>

class GameState : public Omega::AppState
{
public:
	void Initialize() override;
	void Terminate() override;

	void Update(float deltaTime) override;
	void Render() override;
	void DebugUI() override;
private:
	Omega::Physics::Particle& AddParticle(const Omega::Math::Vector3& position);
	void AddSpring(Omega::Physics::Particle& particleA, Omega::Physics::Particle& particleB, float restLength = 0.0f);
	void ClearParticles();

	void UseRawParticles(int count);
	void UseStickParticles(int count);
	void UseTetrahedronParticles(int count);
	void UseCubeParticles(int count);
	void UseBallAndChains(int count);
	void UseRigidBodies(int rows);

	Omega::Graphics::Camera mCamera;
	Omega::Input::InputActionMap mActions;
	Omega::Physics::PhysicsWorld mPhysicsWorld;
	Omega::Physics::PhysicsWorld::Settings mPhysicsSettings;
	Omega::Math::RandomHelper mRandomHelper;

	Omega::Cloth mClothBrazilFlag;
	Omega::Cloth mClothCanadaFlag;

	// ImGui
	std::vector<float> mVecFrames;
	const size_t mMaxFrameSize = 100;
};

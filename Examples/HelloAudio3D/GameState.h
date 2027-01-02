#pragma once

#include <OmegaEngine/Inc/Omega.h>

class GameState final : public Omega::AppState
{
public:
	void Initialize() override;
	void Terminate() override;

	void Update(float deltaTime) override;
	void Render() override;
	void DebugUI() override;

private:
	void MoveCamera(float deltaTime);

	Omega::GameWorld mWorld;
	Omega::CameraService* mCameraService = nullptr;
	Omega::GameObjectHandle mCar;
	Omega::GameObjectHandle mCoin;

	float mCarAngle = 0.0f;
	float mCarSpeed = 15.0f; // in units per second
	float mCoinTime = 0.0f; // until the next sound
};

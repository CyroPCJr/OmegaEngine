#pragma once
#include <OmegaEngine/Inc/Omega.h>

#include <chrono>

// Measures how long a crowd takes to be drawn, with and without the shadows and the lods, and closes. The times go to the log.
class GameState final : public Omega::AppState
{
public:
	void Initialize() override;
	void Terminate() override;

	void Update(float deltaTime) override;
	void Render() override;
	void DebugUI() override;

private:
	using Clock = std::chrono::steady_clock;

	void StartCase();
	void FinishCase();

	Omega::GameWorld mWorld;
	Omega::RenderService* mRenderService = nullptr;

	size_t mCase = 0;
	int mFrame = 0;
	Clock::time_point mStart;
	float mPrepareTime = 0.0f;
	std::vector<float> mPrepareTimes; // in milliseconds
	std::vector<float> mFrameTimes;
};

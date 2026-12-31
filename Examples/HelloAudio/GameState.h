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
	void ShowSounds();
	void ShowMusic();
	void ShowVolumes();

	Omega::Graphics::Camera mCamera;

	Omega::Audio::SoundId mCoin = Omega::Audio::INVALID_SOUND;
	Omega::Audio::SoundId mJump = Omega::Audio::INVALID_SOUND;
	Omega::Audio::SoundId mEngine = Omega::Audio::INVALID_SOUND;
	Omega::Audio::SoundParams mParams;
	Omega::Audio::VoiceId mEngineVoice;
	float mEnginePitch = 1.0f;
	float mFadeTime = 2.0f;
};

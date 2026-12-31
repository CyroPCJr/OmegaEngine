#include "GameState.h"

#include <imgui.h>

using namespace Omega::Audio;
using namespace Omega::Graphics;
using namespace Omega::Input;

namespace
{
	const std::filesystem::path SOUNDS = "../../Assets/Sounds";
}

void GameState::Initialize()
{
	auto& audio = AudioSystem::Get()->get();
	mCoin = audio.LoadSound(SOUNDS / "Coin.wav");
	mJump = audio.LoadSound(SOUNDS / "Jump.wav");
	mEngine = audio.LoadSound(SOUNDS / "Engine.wav");
	audio.PlayMusic(SOUNDS / "Calm.ogg", { .fadeTime = mFadeTime });
}

void GameState::Terminate()
{
	auto& audio = AudioSystem::Get()->get();
	audio.StopMusic();
	audio.UnloadSounds();
}

void GameState::Update([[maybe_unused]] float deltaTime)
{
	auto& input = InputSystem::Get()->get();
	auto& audio = AudioSystem::Get()->get();
	if (input.IsKeyPressed(KeyCode::ONE)) audio.Play(mCoin, mParams);
	if (input.IsKeyPressed(KeyCode::TWO)) audio.Play(mJump, mParams);
}

void GameState::Render()
{
	SimpleDraw::Render(mCamera);
}

void GameState::DebugUI()
{
	const ImVec2 corner = ImGui::GetMainViewport()->Pos;
	ImGui::SetNextWindowPos({ corner.x + 40.0f, corner.y + 40.0f }, ImGuiCond_FirstUseEver);
	ImGui::Begin("Hello Audio", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	if (!AudioSystem::Get()->get().HasDevice())
	{
		ImGui::TextUnformatted("No sound device: everything plays in silence.");
	}
	ShowSounds();
	ShowMusic();
	ShowVolumes();
	ImGui::End();
}

void GameState::ShowSounds()
{
	auto& audio = AudioSystem::Get()->get();
	ImGui::SeparatorText("Sounds");
	if (ImGui::Button("Coin (1)")) audio.Play(mCoin, mParams);
	ImGui::SameLine();
	if (ImGui::Button("Jump (2)")) audio.Play(mJump, mParams);
	ImGui::SliderFloat("Volume", &mParams.volume, 0.0f, 1.0f);
	ImGui::SliderFloat("Pitch", &mParams.pitch, 0.5f, 2.0f);
	ImGui::SliderFloat("Pan", &mParams.pan, -1.0f, 1.0f);

	// A sound in a loop, which changes while it plays
	bool engineOn = audio.IsPlaying(mEngineVoice);
	if (ImGui::Checkbox("Engine", &engineOn))
	{
		if (engineOn) mEngineVoice = audio.Play(mEngine, { .volume = 0.5f, .pitch = mEnginePitch, .loop = true });
		else audio.Stop(mEngineVoice, 0.2f);
	}
	if (ImGui::SliderFloat("Engine speed", &mEnginePitch, 0.5f, 3.0f)) audio.SetPitch(mEngineVoice, mEnginePitch);

	if (ImGui::Button("Pause sounds")) audio.PauseSounds();
	ImGui::SameLine();
	if (ImGui::Button("Resume sounds")) audio.ResumeSounds();
}

void GameState::ShowMusic()
{
	auto& audio = AudioSystem::Get()->get();
	ImGui::SeparatorText("Music");
	if (ImGui::Button("Calm")) audio.PlayMusic(SOUNDS / "Calm.ogg", { .fadeTime = mFadeTime });
	ImGui::SameLine();
	if (ImGui::Button("Battle")) audio.PlayMusic(SOUNDS / "Battle.ogg", { .fadeTime = mFadeTime });
	ImGui::SameLine();
	if (ImGui::Button("Stop")) audio.StopMusic(mFadeTime);
	ImGui::SameLine();
	if (audio.IsMusicPlaying())
	{
		if (ImGui::Button("Pause")) audio.PauseMusic();
	}
	else if (ImGui::Button("Resume"))
	{
		audio.ResumeMusic();
	}
	ImGui::SliderFloat("Fade (seconds)", &mFadeTime, 0.0f, 5.0f);
}

void GameState::ShowVolumes()
{
	auto& audio = AudioSystem::Get()->get();
	ImGui::SeparatorText("Volumes");
	float master = audio.GetMasterVolume();
	float sound = audio.GetSoundVolume();
	float music = audio.GetMusicVolume();
	if (ImGui::SliderFloat("Everything", &master, 0.0f, 1.0f)) audio.SetMasterVolume(master);
	if (ImGui::SliderFloat("All sounds", &sound, 0.0f, 1.0f)) audio.SetSoundVolume(sound);
	if (ImGui::SliderFloat("Music", &music, 0.0f, 1.0f)) audio.SetMusicVolume(music);
}

#include "Precompiled.h"
#include "AudioSystem.h"

#include <miniaudio.h>

using namespace Omega;
using namespace Omega::Audio;

namespace
{
	std::unique_ptr<AudioSystem> sAudioSystem;

	// Avoids clicks when a volume changes while a sound plays
	constexpr uint32_t VOLUME_SMOOTH_FRAMES = 480u;

	// A sound out of reach stops after this time, which is enough for its volume to get to zero
	constexpr uint32_t SILENCE_FRAMES = 4800u;
	constexpr ma_uint64 NEVER = std::numeric_limits<ma_uint64>::max();

	// Half the speed of sound, in units per second. Closer to it, the Doppler effect has no limit.
	constexpr float MAX_SPEED = 343.3f * 0.5f;

	// miniaudio looks to -Z and the engine looks to +Z
	ma_vec3f ToMiniaudio(const Math::Vector3& v)
	{
		return { v.x, v.y, -v.z };
	}

	Math::Vector3 LimitSpeed(const Math::Vector3& velocity, float doppler = 1.0f)
	{
		const float speed = Math::Magnitude(velocity);
		const float limit = MAX_SPEED / std::max(doppler, 1.0f);
		return speed > limit ? velocity * (limit / speed) : velocity;
	}

	ma_uint64 ToMilliseconds(float seconds)
	{
		return static_cast<ma_uint64>(std::max(seconds, 0.0f) * 1000.0f);
	}

	// Owns a sound of miniaudio, which cannot change its address
	class Sound final
	{
	public:
		Sound() = default;
		~Sound()
		{
			if (mInitialized) ma_sound_uninit(&mSound);
		}

		Sound(const Sound&) = delete;
		Sound& operator=(const Sound&) = delete;

		ma_result Load(ma_engine& engine, const std::filesystem::path& path, ma_uint32 flags, ma_sound_group* group)
		{
			ma_sound_config config = ma_sound_config_init_2(&engine);
#if defined(_WIN32)
			config.pFilePathW = path.c_str();
#else
			config.pFilePath = path.c_str();
#endif
			config.flags = flags | MA_SOUND_FLAG_NO_SPATIALIZATION;
			config.pInitialAttachment = group;
			const ma_result result = ma_sound_init_ex(&engine, &config, &mSound);
			mInitialized = result == MA_SUCCESS;
			return result;
		}

		ma_result Copy(ma_engine& engine, Sound& source, ma_uint32 flags, ma_sound_group* group)
		{
			const ma_result result = ma_sound_init_copy(&engine, source.Get(), flags, group, &mSound);
			mInitialized = result == MA_SUCCESS;
			return result;
		}

		// A sound inside a paused group is still active
		bool IsActive() const { return ma_sound_is_playing(&mSound) && !ma_sound_at_end(&mSound); }

		void Stop(float fadeTime)
		{
			if (const ma_uint64 milliseconds = ToMilliseconds(fadeTime); milliseconds > 0u)
			{
				ma_sound_stop_with_fade_in_milliseconds(&mSound, milliseconds);
			}
			else
			{
				ma_sound_stop(&mSound);
			}
		}

		ma_sound* Get() { return &mSound; }

	private:
		ma_sound mSound{};
		bool mInitialized = false;
	};

	struct Voice
	{
		std::optional<Sound> sound;
		uint32_t generation = 0u;

		// Only for the sounds in 3D
		bool spatial = false;
		Math::Vector3 position;
		float maxDistance = 0.0f;
		float doppler = 0.0f;
		// A sound in a loop waits while it is out of reach, to not spend time on silence. The others go on,
		// because they have to end at the right time.
		bool canWait = false;
		bool waiting = false;

		bool IsActive() const { return sound && (waiting || sound->IsActive()); }
	};
}

struct AudioSystem::Mixer
{
	Mixer() = default;
	~Mixer()
	{
		// The sounds first, because they use everything else
		fadingMusic.clear();
		music.reset();
		for (auto& voice : voices)
		{
			voice.sound.reset();
		}
		sounds.clear();
		if (hasMusicGroup) ma_sound_group_uninit(&musicGroup);
		if (hasSoundGroup) ma_sound_group_uninit(&soundGroup);
		if (hasEngine) ma_engine_uninit(&engine);
		if (hasFiles) ma_resource_manager_uninit(&files);
		if (hasContext) ma_context_uninit(&context);
	}

	Mixer(const Mixer&) = delete;
	Mixer& operator=(const Mixer&) = delete;

	ma_result Initialize(AudioOutput audioOutput)
	{
		output = audioOutput;
		ma_result result = output == AudioOutput::Device ? OpenDevice() : OpenMemory();
		if (result != MA_SUCCESS) return result;
		hasEngine = true;

		result = InitializeGroup(soundGroup);
		if (result != MA_SUCCESS) return result;
		hasSoundGroup = true;

		result = InitializeGroup(musicGroup);
		hasMusicGroup = result == MA_SUCCESS;
		return result;
	}

	Voice* Find(VoiceId id)
	{
		if (!id.IsValid() || id.index >= voices.size()) return nullptr;
		auto& voice = voices[id.index];
		return voice.generation == id.generation && voice.IsActive() ? &voice : nullptr;
	}

	void Place(Voice& voice, const Math::Vector3& position, const Math::Vector3& velocity)
	{
		voice.position = position;
		const ma_vec3f place = ToMiniaudio(position);
		const ma_vec3f speed = ToMiniaudio(LimitSpeed(velocity, voice.doppler));
		ma_sound* handle = voice.sound->Get();
		ma_sound_set_position(handle, place.x, place.y, place.z);
		ma_sound_set_velocity(handle, speed.x, speed.y, speed.z);
		UpdateWaiting(voice);
	}

	void UpdateWaiting(Voice& voice)
	{
		if (!voice.canWait) return;
		const bool outOfReach = Math::DistanceSqr(voice.position, listenerPosition) >= voice.maxDistance * voice.maxDistance;
		if (outOfReach == voice.waiting) return;

		voice.waiting = outOfReach;
		ma_sound* handle = voice.sound->Get();
		if (outOfReach)
		{
			ma_sound_set_stop_time_in_pcm_frames(handle, ma_engine_get_time_in_pcm_frames(&engine) + SILENCE_FRAMES);
		}
		else
		{
			ma_sound_set_stop_time_in_pcm_frames(handle, NEVER);
			ma_sound_start(handle);
		}
	}

	void RemoveFadedMusic()
	{
		std::erase_if(fadingMusic, [](const auto& sound) { return !sound->IsActive(); });
	}

	void StopMusic(float fadeTime)
	{
		RemoveFadedMusic();
		if (music == nullptr) return;
		music->Stop(fadeTime);
		if (music->IsActive()) fadingMusic.push_back(std::move(music));
		music.reset();
	}

	ma_context context{};
	ma_resource_manager files{};
	ma_engine engine{};
	ma_sound_group soundGroup{};
	ma_sound_group musicGroup{};
	bool hasContext = false;
	bool hasFiles = false;
	bool hasEngine = false;
	bool hasSoundGroup = false;
	bool hasMusicGroup = false;

	AudioOutput output = AudioOutput::Device;
	float masterVolume = 1.0f;
	float soundVolume = 1.0f;
	float musicVolume = 1.0f;

	std::map<std::filesystem::path, SoundId> soundIds;
	std::unordered_map<SoundId, std::unique_ptr<Sound>> sounds;
	SoundId lastSoundId = INVALID_SOUND; // not used again after UnloadSounds()
	std::array<Voice, MAX_VOICES> voices;
	Math::Vector3 listenerPosition;
	Math::Vector3 listenerUp = Listener{}.up;

	std::unique_ptr<Sound> music;
	std::vector<std::unique_ptr<Sound>> fadingMusic;

private:
	static ma_engine_config GetEngineConfig()
	{
		ma_engine_config config = ma_engine_config_init();
		config.defaultVolumeSmoothTimeInPCMFrames = VOLUME_SMOOTH_FRAMES;
		return config;
	}

	ma_result OpenDevice()
	{
		// Without a device, miniaudio already uses its silent one by itself
		ma_engine_config config = GetEngineConfig();
		const ma_result result = ma_engine_init(&config, &engine);
		if (result == MA_SUCCESS) return result;

		// The device exists but does not start, for example because another program holds it
		LOG("AudioSystem -- Failed to start the device: %s", ma_result_description(result));
		const ma_backend silent = ma_backend_null;
		const ma_result contextResult = ma_context_init(&silent, 1, nullptr, &context);
		if (contextResult != MA_SUCCESS) return contextResult;
		hasContext = true;
		config.pContext = &context;
		return ma_engine_init(&config, &engine);
	}

	// Reads the files in Mix() instead of on another thread, so the samples are always the same
	ma_result OpenMemory()
	{
		ma_resource_manager_config filesConfig = ma_resource_manager_config_init();
		filesConfig.decodedFormat = ma_format_f32;
		filesConfig.decodedSampleRate = MIX_SAMPLE_RATE;
		filesConfig.jobThreadCount = 0;
		filesConfig.flags = MA_RESOURCE_MANAGER_FLAG_NON_BLOCKING | MA_RESOURCE_MANAGER_FLAG_NO_THREADING;
		const ma_result result = ma_resource_manager_init(&filesConfig, &files);
		if (result != MA_SUCCESS) return result;
		hasFiles = true;

		ma_engine_config config = GetEngineConfig();
		config.noDevice = MA_TRUE;
		config.channels = MIX_CHANNELS;
		config.sampleRate = MIX_SAMPLE_RATE;
		config.pResourceManager = &files;
		return ma_engine_init(&config, &engine);
	}

	ma_result InitializeGroup(ma_sound_group& group)
	{
		ma_sound_group_config config = ma_sound_group_config_init_2(&engine);
		config.flags = MA_SOUND_FLAG_NO_SPATIALIZATION;
		config.volumeSmoothTimeInPCMFrames = VOLUME_SMOOTH_FRAMES;
		return ma_sound_group_init_ex(&engine, &config, &group);
	}
};

bool AudioSystem::StaticInitialize(AudioOutput output)
{
	OMEGAASSERT(sAudioSystem == nullptr, "AudioSystem -- System already initialized.");
	sAudioSystem = std::make_unique<AudioSystem>();
	if (!sAudioSystem->Initialize(output))
	{
		sAudioSystem.reset();
		return false;
	}
	return true;
}

void AudioSystem::StaticTerminate()
{
	if (sAudioSystem)
	{
		sAudioSystem->Terminate();
		sAudioSystem.reset();
	}
}

std::optional<std::reference_wrapper<AudioSystem>> AudioSystem::Get()
{
	return sAudioSystem ? std::make_optional(std::ref(*sAudioSystem)) : std::nullopt;
}

AudioSystem::AudioSystem() noexcept = default;

AudioSystem::~AudioSystem()
{
	OMEGAASSERT(mMixer == nullptr, "AudioSystem -- Terminate() must be called to clean up.");
}

bool AudioSystem::Initialize(AudioOutput output)
{
	OMEGAASSERT(mMixer == nullptr, "AudioSystem -- System already initialized.");
	LOG("AudioSystem -- Initializing...");

	auto mixer = std::make_unique<Mixer>();
	if (const ma_result result = mixer->Initialize(output); result != MA_SUCCESS)
	{
		LOG("AudioSystem -- Failed to initialize: %s", ma_result_description(result));
		return false;
	}
	mMixer = std::move(mixer);

	if (output == AudioOutput::Device && !HasDevice())
	{
		LOG("AudioSystem -- No sound device. The sounds play in silence.");
	}
	LOG("AudioSystem -- System initialized.");
	return true;
}

void AudioSystem::Terminate()
{
	mMixer.reset();
	LOG("AudioSystem -- System terminated.");
}

bool AudioSystem::HasDevice() const
{
	const ma_device* device = ma_engine_get_device(&mMixer->engine);
	return device != nullptr && device->pContext->backend != ma_backend_null;
}

SoundId AudioSystem::LoadSound(const std::filesystem::path& path)
{
	if (const auto iter = mMixer->soundIds.find(path); iter != mMixer->soundIds.end())
	{
		return iter->second;
	}

	// It only keeps the samples in memory. The voices play copies of it.
	auto sound = std::make_unique<Sound>();
	const ma_result result = sound->Load(mMixer->engine, path, MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_DEFAULT_ATTACHMENT, nullptr);
	if (result != MA_SUCCESS)
	{
		LOG("AudioSystem -- Failed to load %s: %s", path.string().c_str(), ma_result_description(result));
		return INVALID_SOUND;
	}

	const SoundId id = ++mMixer->lastSoundId;
	mMixer->sounds.emplace(id, std::move(sound));
	mMixer->soundIds.emplace(path, id);
	return id;
}

void AudioSystem::UnloadSounds()
{
	StopSounds();
	mMixer->sounds.clear();
	mMixer->soundIds.clear();
}

VoiceId AudioSystem::Play(SoundId sound, const SoundParams& params)
{
	return PlayVoice(sound, params, nullptr);
}

VoiceId AudioSystem::Play3D(SoundId sound, const SpatialParams& spatial, const SoundParams& params)
{
	return PlayVoice(sound, params, &spatial);
}

VoiceId AudioSystem::PlayVoice(SoundId sound, const SoundParams& params, const SpatialParams* spatial)
{
	const auto iter = mMixer->sounds.find(sound);
	if (iter == mMixer->sounds.end()) return {};

	const auto voice = std::ranges::find_if(mMixer->voices, [](const Voice& v) { return !v.IsActive(); });
	if (voice == mMixer->voices.end()) return {};

	// Changing the pitch is most of the cost of a sound, even when the pitch is 1
	ma_uint32 flags = 0u;
	if (spatial == nullptr) flags |= MA_SOUND_FLAG_NO_SPATIALIZATION;
	if (params.fixedPitch && params.pitch == 1.0f) flags |= MA_SOUND_FLAG_NO_PITCH;

	voice->sound.emplace();
	if (const ma_result result = voice->sound->Copy(mMixer->engine, *iter->second, flags, &mMixer->soundGroup); result != MA_SUCCESS)
	{
		LOG("AudioSystem -- Failed to play a sound: %s", ma_result_description(result));
		voice->sound.reset();
		return {};
	}

	voice->generation = std::max(voice->generation + 1u, 1u); // never zero, even after it wraps around
	const VoiceId id{ static_cast<uint32_t>(voice - mMixer->voices.begin()), voice->generation };

	ma_sound* handle = voice->sound->Get();
	ma_sound_set_volume(handle, std::max(params.volume, 0.0f));
	OMEGAASSERT(params.pitch > 0.0f, "AudioSystem -- Invalid pitch: %.3f", params.pitch);
	ma_sound_set_pitch(handle, params.pitch); // ignores the invalid ones
	ma_sound_set_pan(handle, std::clamp(params.pan, -1.0f, 1.0f));
	ma_sound_set_looping(handle, params.loop);

	voice->spatial = spatial != nullptr;
	voice->canWait = voice->spatial && params.loop;
	voice->waiting = false;
	if (spatial != nullptr)
	{
		OMEGAASSERT(spatial->minDistance >= 0.0f && spatial->maxDistance > spatial->minDistance,
			"AudioSystem -- Invalid distances: %.3f and %.3f", spatial->minDistance, spatial->maxDistance);
		voice->maxDistance = spatial->maxDistance;
		voice->doppler = params.fixedPitch ? 0.0f : std::max(spatial->doppler, 0.0f);
		ma_sound_set_attenuation_model(handle, ma_attenuation_model_linear);
		ma_sound_set_min_distance(handle, spatial->minDistance);
		ma_sound_set_max_distance(handle, spatial->maxDistance);
		ma_sound_set_doppler_factor(handle, voice->doppler);
		mMixer->Place(*voice, spatial->position, spatial->velocity);
	}

	ma_sound_start(handle);
	return id;
}

void AudioSystem::Stop(VoiceId voice, float fadeTime)
{
	if (Voice* found = mMixer->Find(voice))
	{
		// A waiting sound is already silent, so it does not need to fade
		found->sound->Stop(found->waiting ? 0.0f : fadeTime);
		found->canWait = false;
		found->waiting = false;
	}
}

void AudioSystem::StopSounds()
{
	for (auto& voice : mMixer->voices)
	{
		voice.sound.reset();
	}
}

bool AudioSystem::IsPlaying(VoiceId voice) const
{
	return mMixer->Find(voice) != nullptr;
}

void AudioSystem::SetVolume(VoiceId voice, float volume)
{
	if (Voice* found = mMixer->Find(voice)) ma_sound_set_volume(found->sound->Get(), std::max(volume, 0.0f));
}

void AudioSystem::SetPitch(VoiceId voice, float pitch)
{
	OMEGAASSERT(pitch > 0.0f, "AudioSystem -- Invalid pitch: %.3f", pitch);
	if (Voice* found = mMixer->Find(voice)) ma_sound_set_pitch(found->sound->Get(), pitch);
}

void AudioSystem::SetPan(VoiceId voice, float pan)
{
	if (Voice* found = mMixer->Find(voice)) ma_sound_set_pan(found->sound->Get(), std::clamp(pan, -1.0f, 1.0f));
}

void AudioSystem::SetPosition(VoiceId voice, const Math::Vector3& position, const Math::Vector3& velocity)
{
	if (Voice* found = mMixer->Find(voice); found && found->spatial) mMixer->Place(*found, position, velocity);
}

void AudioSystem::SetListener(const Listener& listener)
{
	const ma_vec3f position = ToMiniaudio(listener.position);
	const ma_vec3f direction = ToMiniaudio(listener.direction);
	const ma_vec3f velocity = ToMiniaudio(LimitSpeed(listener.velocity));
	ma_engine_listener_set_position(&mMixer->engine, 0u, position.x, position.y, position.z);
	ma_engine_listener_set_direction(&mMixer->engine, 0u, direction.x, direction.y, direction.z);
	ma_engine_listener_set_velocity(&mMixer->engine, 0u, velocity.x, velocity.y, velocity.z);
	if (listener.up != mMixer->listenerUp) // miniaudio does not protect this one from the thread that mixes
	{
		const ma_vec3f up = ToMiniaudio(listener.up);
		ma_engine_listener_set_world_up(&mMixer->engine, 0u, up.x, up.y, up.z);
		mMixer->listenerUp = listener.up;
	}

	mMixer->listenerPosition = listener.position;
	for (auto& voice : mMixer->voices)
	{
		if (voice.IsActive()) mMixer->UpdateWaiting(voice);
	}
}

void AudioSystem::PauseSounds()
{
	ma_sound_group_stop(&mMixer->soundGroup);
}

void AudioSystem::ResumeSounds()
{
	ma_sound_group_start(&mMixer->soundGroup);
}

bool AudioSystem::PlayMusic(const std::filesystem::path& path, const MusicParams& params)
{
	// The loop is set here because miniaudio reads the first two seconds at once. A shorter music
	// that only loops later would have silence after its end.
	ma_uint32 flags = MA_SOUND_FLAG_STREAM;
	if (params.loop) flags |= MA_SOUND_FLAG_LOOPING;
	auto music = std::make_unique<Sound>();
	if (const ma_result result = music->Load(mMixer->engine, path, flags, &mMixer->musicGroup); result != MA_SUCCESS)
	{
		LOG("AudioSystem -- Failed to play %s: %s", path.string().c_str(), ma_result_description(result));
		return false;
	}

	mMixer->StopMusic(params.fadeTime);

	ma_sound* handle = music->Get();
	ma_sound_set_volume(handle, std::max(params.volume, 0.0f));
	if (const ma_uint64 milliseconds = ToMilliseconds(params.fadeTime); milliseconds > 0u)
	{
		ma_sound_set_fade_in_milliseconds(handle, 0.0f, 1.0f, milliseconds);
	}
	ma_sound_start(handle);
	mMixer->music = std::move(music);
	return true;
}

void AudioSystem::StopMusic(float fadeTime)
{
	mMixer->StopMusic(fadeTime);
}

void AudioSystem::PauseMusic()
{
	if (mMixer->music) mMixer->music->Stop(0.0f);
}

void AudioSystem::ResumeMusic()
{
	// Without this check, a music that has ended would start again
	if (mMixer->music && !ma_sound_at_end(mMixer->music->Get())) ma_sound_start(mMixer->music->Get());
}

bool AudioSystem::IsMusicPlaying() const
{
	return mMixer->music && mMixer->music->IsActive();
}

void AudioSystem::SetMasterVolume(float volume)
{
	mMixer->masterVolume = std::clamp(volume, 0.0f, 1.0f);
	ma_engine_set_volume(&mMixer->engine, mMixer->masterVolume);
}

void AudioSystem::SetSoundVolume(float volume)
{
	mMixer->soundVolume = std::clamp(volume, 0.0f, 1.0f);
	ma_sound_group_set_volume(&mMixer->soundGroup, mMixer->soundVolume);
}

void AudioSystem::SetMusicVolume(float volume)
{
	mMixer->musicVolume = std::clamp(volume, 0.0f, 1.0f);
	ma_sound_group_set_volume(&mMixer->musicGroup, mMixer->musicVolume);
}

float AudioSystem::GetMasterVolume() const
{
	return mMixer->masterVolume;
}

float AudioSystem::GetSoundVolume() const
{
	return mMixer->soundVolume;
}

float AudioSystem::GetMusicVolume() const
{
	return mMixer->musicVolume;
}

void AudioSystem::Mix(std::span<float> samples)
{
	OMEGAASSERT(mMixer->output == AudioOutput::Memory, "AudioSystem -- The device already takes the samples.");
	if (mMixer->output != AudioOutput::Memory) return;

	// In small parts, because the music is read from the file between them
	constexpr size_t PART = MIX_SAMPLE_RATE / 100u * MIX_CHANNELS;
	while (!samples.empty())
	{
		while (ma_resource_manager_process_next_job(&mMixer->files) == MA_SUCCESS) {}

		const auto part = samples.first(std::min(PART, samples.size()));
		std::ranges::fill(part, 0.0f);
		ma_engine_read_pcm_frames(&mMixer->engine, part.data(), part.size() / MIX_CHANNELS, nullptr);
		samples = samples.subspan(part.size());
	}
}

#include "audio_system.hpp"

#include "engine/core/log.hpp"

#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace engine::audio {

namespace {

struct OneShotSound {
    std::vector<float> pcm;
    ma_audio_buffer buffer{};
    ma_sound sound{};
    bool active = false;
    bool ownsFile = false;
};

std::vector<float> synthesize(float durationSec, float startFreq, float endFreq, float volume) {
    constexpr ma_uint32 sampleRate = 44100;
    const ma_uint32 frameCount = static_cast<ma_uint32>(durationSec * static_cast<float>(sampleRate));
    std::vector<float> pcm(frameCount);
    for (ma_uint32 i = 0; i < frameCount; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(frameCount);
        const float freq = startFreq + (endFreq - startFreq) * t;
        const float env = std::exp(-t * 6.0f);
        const float noise = (static_cast<float>((i * 1103515245u + 12345u) % 1000u) / 500.0f) - 1.0f;
        const float tone = std::sin(2.0f * 3.14159265f * freq * static_cast<float>(i) / static_cast<float>(sampleRate));
        pcm[i] = (tone * 0.35f + noise * 0.65f) * env * volume;
    }
    return pcm;
}

} // namespace

struct AudioSystem::Impl {
    ma_engine engine{};
    std::vector<std::unique_ptr<OneShotSound>> oneShots;
};

AudioSystem::AudioSystem() = default;

AudioSystem::~AudioSystem() {
    shutdown();
}

bool AudioSystem::init() {
    if (m_initialized) return true;

    auto* impl = new Impl();
    if (ma_engine_init(nullptr, &impl->engine) != MA_SUCCESS) {
        delete impl;
        core::Log::error("miniaudio: falha ao iniciar engine");
        return false;
    }

    m_engine = impl;
    m_initialized = true;
    core::Log::info("AudioSystem inicializado (miniaudio)");
    return true;
}

void AudioSystem::shutdown() {
    if (!m_initialized || !m_engine) return;
    auto* impl = static_cast<Impl*>(m_engine);
    for (auto& shot : impl->oneShots) {
        if (shot && shot->active) {
            ma_sound_uninit(&shot->sound);
            if (!shot->ownsFile) {
                ma_audio_buffer_uninit(&shot->buffer);
            }
        }
    }
    impl->oneShots.clear();
    ma_engine_uninit(&impl->engine);
    delete impl;
    m_engine = nullptr;
    m_initialized = false;
}

void AudioSystem::playProcedural(float durationSec, float startFreq, float endFreq, float volume) {
    if (!m_initialized || !m_engine) return;
    auto* impl = static_cast<Impl*>(m_engine);

    impl->oneShots.erase(
        std::remove_if(impl->oneShots.begin(), impl->oneShots.end(),
                       [](const std::unique_ptr<OneShotSound>& s) {
                           if (!s || !s->active) return true;
                           if (!ma_sound_is_playing(&s->sound)) {
                               ma_sound_uninit(&s->sound);
                               if (!s->ownsFile) {
                                   ma_audio_buffer_uninit(&s->buffer);
                               }
                               return true;
                           }
                           return false;
                       }),
        impl->oneShots.end());

    auto shot = std::make_unique<OneShotSound>();
    shot->pcm = synthesize(durationSec, startFreq, endFreq, volume);
    const ma_audio_buffer_config bufferConfig = ma_audio_buffer_config_init(
        ma_format_f32, 1, static_cast<ma_uint32>(shot->pcm.size()), shot->pcm.data(), nullptr);
    if (ma_audio_buffer_init(&bufferConfig, &shot->buffer) != MA_SUCCESS) return;

    ma_sound_config soundConfig = ma_sound_config_init();
    soundConfig.pDataSource = &shot->buffer;
    if (ma_sound_init_ex(&impl->engine, &soundConfig, &shot->sound) != MA_SUCCESS) {
        ma_audio_buffer_uninit(&shot->buffer);
        return;
    }

    ma_sound_start(&shot->sound);
    shot->active = true;
    impl->oneShots.push_back(std::move(shot));
}

bool AudioSystem::playSoundFile(const std::string& path, float volume) {
    if (!m_initialized || !m_engine) return false;
    auto* impl = static_cast<Impl*>(m_engine);

    impl->oneShots.erase(
        std::remove_if(impl->oneShots.begin(), impl->oneShots.end(),
                       [](const std::unique_ptr<OneShotSound>& s) {
                           if (!s || !s->active) return true;
                           if (!ma_sound_is_playing(&s->sound)) {
                               ma_sound_uninit(&s->sound);
                               if (!s->ownsFile) {
                                   ma_audio_buffer_uninit(&s->buffer);
                               }
                               return true;
                           }
                           return false;
                       }),
        impl->oneShots.end());

    auto shot = std::make_unique<OneShotSound>();
    ma_sound_config soundConfig = ma_sound_config_init();
    soundConfig.pFilePath = path.c_str();
    if (ma_sound_init_ex(&impl->engine, &soundConfig, &shot->sound) != MA_SUCCESS) {
        return false;
    }

    ma_sound_set_volume(&shot->sound, volume);
    ma_sound_start(&shot->sound);
    shot->active = true;
    shot->ownsFile = true;
    impl->oneShots.push_back(std::move(shot));
    return true;
}

void AudioSystem::playOrFallback(const std::string& path, float volume,
                                 float durationSec, float startFreq, float endFreq, float fallbackVolume) {
    if (!playSoundFile(path, volume)) {
        playProcedural(durationSec, startFreq, endFreq, fallbackVolume);
    }
}

void AudioSystem::playGunshot() {
    playOrFallback("assets/audio/gunshot.wav", 0.7f, 0.12f, 180.0f, 60.0f, 0.55f);
}

void AudioSystem::playLaserShot() {
    playOrFallback("assets/audio/laser_shot.wav", 0.65f, 0.09f, 1200.0f, 400.0f, 0.35f);
}

void AudioSystem::playLaserImpact() {
    playOrFallback("assets/audio/laser_impact.wav", 0.6f, 0.06f, 800.0f, 200.0f, 0.28f);
}

void AudioSystem::playFootstep() {
    playOrFallback("assets/audio/footstep.wav", 0.5f, 0.08f, 90.0f, 40.0f, 0.22f);
}

void AudioSystem::playReload() {
    playOrFallback("assets/audio/reload.wav", 0.55f, 0.18f, 220.0f, 140.0f, 0.28f);
}

void AudioSystem::playEvent3D(const std::string& eventName, float x, float y, float z) {
    (void)x; (void)y; (void)z;
    if (!m_initialized) return;
    if (eventName == "rocket_exhaust") {
        playProcedural(0.06f, 70.0f, 35.0f, 0.12f);
    }
}

void AudioSystem::setListener(float x, float y, float z, float fx, float fy, float fz) {
    if (!m_initialized || !m_engine) return;
    auto* impl = static_cast<Impl*>(m_engine);
    ma_engine_listener_set_position(&impl->engine, 0, x, y, z);
    ma_engine_listener_set_direction(&impl->engine, 0, fx, fy, fz);
    ma_engine_listener_set_world_up(&impl->engine, 0, 0.0f, 1.0f, 0.0f);
}

} // namespace engine::audio

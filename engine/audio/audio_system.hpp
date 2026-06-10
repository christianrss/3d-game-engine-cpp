#pragma once

#include <string>

struct ma_engine;

namespace engine::audio {

/// @brief Áudio 3D com miniaudio — passos, motor, disparos.
class AudioSystem {
public:
    AudioSystem();
    ~AudioSystem();

    bool init();
    void shutdown();

    void playGunshot();
    void playLaserShot();
    void playLaserImpact();
    void playFootstep();
    void playReload();
    void playEvent3D(const std::string& eventName, float x, float y, float z);
    void setListener(float x, float y, float z, float forwardX, float forwardY, float forwardZ);

    /// Toca arquivo WAV/OGG; retorna false se falhar (caller pode usar fallback).
    bool playSoundFile(const std::string& path, float volume = 1.0f);

private:
    void playProcedural(float durationSec, float startFreq, float endFreq, float volume);
    void playOrFallback(const std::string& path, float volume,
                        float durationSec, float startFreq, float endFreq, float fallbackVolume);

    struct Impl;
    Impl* m_engine = nullptr;
    bool m_initialized = false;
};

} // namespace engine::audio

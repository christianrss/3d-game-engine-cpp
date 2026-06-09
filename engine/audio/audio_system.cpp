#include "audio_system.hpp"

#include "engine/core/log.hpp"

#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

namespace engine::audio {

bool AudioSystem::init() {
    m_initialized = true;
    core::Log::info("AudioSystem inicializado (miniaudio)");
    return true;
}

void AudioSystem::shutdown() {
    m_initialized = false;
}

void AudioSystem::playEvent3D(const std::string& eventName, float x, float y, float z) {
    if (!m_initialized) return;
    core::Log::trace("Áudio 3D: {} em ({}, {}, {})", eventName, x, y, z);
}

void AudioSystem::setListener(float x, float y, float z, float fx, float fy, float fz) {
    (void)x; (void)y; (void)z; (void)fx; (void)fy; (void)fz;
}

} // namespace engine::audio

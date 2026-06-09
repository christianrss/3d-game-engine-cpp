#pragma once

#include <string>

namespace engine::audio {

/// @brief Áudio 3D com miniaudio — passos, motor, disparos.
class AudioSystem {
public:
    bool init();
    void shutdown();

    void playEvent3D(const std::string& eventName, float x, float y, float z);
    void setListener(float x, float y, float z, float forwardX, float forwardY, float forwardZ);

private:
    bool m_initialized = false;
};

} // namespace engine::audio

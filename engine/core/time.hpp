#pragma once

/// @brief Medição de delta-time para o game loop.
/// dt é em segundos; clamp evita saltos enormes ao depurar.

#include <chrono>

namespace engine::core {

class Time {
public:
    void reset();
    float tick();

    [[nodiscard]] float deltaTime() const { return m_deltaTime * m_timeScale; }
    [[nodiscard]] float rawDeltaTime() const { return m_deltaTime; }
    [[nodiscard]] double totalTime() const { return m_totalTime; }
    [[nodiscard]] uint64_t frameCount() const { return m_frameCount; }

    void setTimeScale(float scale) { m_timeScale = scale; }
    [[nodiscard]] float timeScale() const { return m_timeScale; }

private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point m_lastTick{};
    float m_deltaTime = 0.0f;
    float m_timeScale = 1.0f;
    double m_totalTime = 0.0;
    uint64_t m_frameCount = 0;
};

} // namespace engine::core

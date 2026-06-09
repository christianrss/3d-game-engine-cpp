#include "time.hpp"

#include <algorithm>

namespace engine::core {

void Time::reset() {
    m_lastTick = Clock::now();
    m_deltaTime = 0.0f;
    m_totalTime = 0.0;
    m_frameCount = 0;
}

float Time::tick() {
    const auto now = Clock::now();
    const auto elapsed = std::chrono::duration<double>(now - m_lastTick);
    m_lastTick = now;

    m_deltaTime = static_cast<float>(std::min(elapsed.count(), 0.25));
    m_totalTime += m_deltaTime;
    ++m_frameCount;
    return m_deltaTime;
}

} // namespace engine::core

#include "time_of_day.hpp"

#include <cmath>
#include <glm/glm.hpp>

namespace engine::world {

namespace {

float smoothstep(float edge0, float edge1, float x) {
    const float t = glm::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

} // namespace

void TimeOfDaySystem::advance(TimeOfDayState& state, float dt) {
    const float hourPerSecond = 24.0f / state.dayDurationSeconds;
    state.hours = std::fmod(state.hours + hourPerSecond * dt, 24.0f);
    if (state.hours < 0.0f) state.hours += 24.0f;
    const TimeOfDayState evaluated = evaluate(state.hours);
    state.blendNight = evaluated.blendNight;
    state.sunDirection = evaluated.sunDirection;
    state.sunColor = evaluated.sunColor;
    state.ambientColor = evaluated.ambientColor;
    state.sunIntensity = evaluated.sunIntensity;
    state.exposure = evaluated.exposure;
}

TimeOfDayState TimeOfDaySystem::evaluate(float hours) {
    TimeOfDayState out;
    out.hours = hours;

    const float sunAngle = ((hours / 24.0f) * 2.0f * 3.14159265f) - (3.14159265f * 0.5f);
    out.sunDirection = glm::normalize(math::Vec3(std::cos(sunAngle) * 0.35f, std::sin(sunAngle), 0.25f));

    const float dusk = smoothstep(18.0f, 21.0f, hours);
    const float dawn = 1.0f - smoothstep(4.0f, 7.0f, hours);
    const float night = glm::clamp(dusk + dawn, 0.0f, 1.0f);
    out.blendNight = night;

    const math::Vec3 daySun{3.2f, 3.0f, 2.7f};
    const math::Vec3 nightSun{0.25f, 0.35f, 0.65f};
    out.sunColor = glm::mix(daySun, nightSun, night);
    out.ambientColor = glm::mix(math::Vec3(0.10f, 0.11f, 0.13f), math::Vec3(0.03f, 0.035f, 0.06f), night);
    out.sunIntensity = glm::mix(1.5f, 0.25f, night);
    out.exposure = glm::mix(1.25f, 0.95f, night);
    return out;
}

} // namespace engine::world

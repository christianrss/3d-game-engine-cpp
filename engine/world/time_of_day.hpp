#pragma once

#include "engine/math/types.hpp"

namespace engine::world {

struct TimeOfDayState {
    float hours = 8.0f;
    float dayDurationSeconds = 600.0f;
    float blendNight = 0.0f;
    math::Vec3 sunDirection{0.3f, 0.85f, 0.2f};
    math::Vec3 sunColor{3.0f, 2.9f, 2.6f};
    math::Vec3 ambientColor{0.08f, 0.09f, 0.12f};
    float sunIntensity = 1.4f;
    float exposure = 1.2f;
};

class TimeOfDaySystem {
public:
    void advance(TimeOfDayState& state, float dt);
    [[nodiscard]] static TimeOfDayState evaluate(float hours);
};

} // namespace engine::world

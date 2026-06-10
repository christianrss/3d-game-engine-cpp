#pragma once

#include "engine/math/types.hpp"

#include <string>

namespace engine::save {

struct SaveSnapshot {
    float timeOfDayHours = 8.0f;
    math::Vec3 playerPosition{0.0f};
    bool inVehicle = false;
};

bool saveToFile(const SaveSnapshot& snapshot, const std::string& path);
bool loadFromFile(SaveSnapshot& snapshot, const std::string& path);

} // namespace engine::save

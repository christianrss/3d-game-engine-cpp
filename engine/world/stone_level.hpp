#pragma once

#include "engine/math/types.hpp"

#include <string>
#include <vector>

namespace engine::world {

struct StoneBlockDef {
    std::string type;
    math::Vec3 position{0.0f};
    math::Vec3 size{1.0f, 1.0f, 1.0f};
    std::string material = "stone";
    float rotationY = 0.0f;
};

struct StoneStackDef {
    math::Vec3 origin{0.0f};
    std::string pattern;
    std::string material = "stone";
};

struct StoneTargetDef {
    std::string type;
    math::Vec3 position{0.0f};
    float health = 50.0f;
    float score = 500.0f;
};

struct StoneLevel {
    std::string id;
    std::string name;
    std::string hdri;
    math::Vec3 spawnPosition{0.0f, 1.8f, -8.0f};
    float spawnYaw = 0.0f;
    int stonesAllowed = 8;
    std::string objectiveType = "destroy_percent";
    float objectiveTarget = 70.0f;
    math::Vec2 groundSize{40.0f, 40.0f};
    std::string groundTexture = "gravel";
    std::vector<StoneBlockDef> structures;
    std::vector<StoneStackDef> stacks;
    std::vector<StoneTargetDef> targets;
};

[[nodiscard]] StoneLevel loadStoneLevel(const std::string& path);

} // namespace engine::world

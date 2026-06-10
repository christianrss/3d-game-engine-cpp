#include "stone_level.hpp"

#include "engine/core/log.hpp"

#include <fstream>
#include <nlohmann/json.hpp>

namespace engine::world {

namespace {

math::Vec3 readVec3(const nlohmann::json& arr) {
    return {arr.at(0).get<float>(), arr.at(1).get<float>(), arr.at(2).get<float>()};
}

} // namespace

StoneLevel loadStoneLevel(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        core::Log::error("Stone level não encontrado: {}", path);
        return {};
    }

    const nlohmann::json root = nlohmann::json::parse(in);
    StoneLevel level;
    level.id = root.value("id", "");
    level.name = root.value("name", "Level");
    level.hdri = root.value("hdri", "assets/stone_siege/hdri/quarry_day.hdr");
    level.stonesAllowed = root.value("stones_allowed", 8);

    if (root.contains("spawn")) {
        const auto& spawn = root.at("spawn");
        if (spawn.contains("position")) level.spawnPosition = readVec3(spawn.at("position"));
        level.spawnYaw = spawn.value("yaw", 0.0f);
    }

    if (root.contains("objective")) {
        const auto& obj = root.at("objective");
        level.objectiveType = obj.value("type", "destroy_percent");
        level.objectiveTarget = obj.value("target", 70.0f);
    }

    if (root.contains("ground")) {
        const auto& ground = root.at("ground");
        if (ground.contains("size")) {
            const auto& sz = ground.at("size");
            level.groundSize = {sz.at(0).get<float>(), sz.at(1).get<float>()};
        }
        level.groundTexture = ground.value("texture", "gravel");
    }

    if (root.contains("structures")) {
        for (const auto& s : root.at("structures")) {
            StoneBlockDef block;
            block.type = s.value("type", "block_stone");
            block.position = readVec3(s.at("pos"));
            if (s.contains("size")) block.size = readVec3(s.at("size"));
            block.material = s.value("material", "stone");
            block.rotationY = s.value("rot_y", 0.0f);
            level.structures.push_back(block);
        }
    }

    if (root.contains("stacks")) {
        for (const auto& st : root.at("stacks")) {
            StoneStackDef stack;
            stack.origin = readVec3(st.at("origin"));
            stack.pattern = st.value("pattern", "pyramid_3x3");
            stack.material = st.value("material", "stone");
            level.stacks.push_back(stack);
        }
    }

    if (root.contains("targets")) {
        for (const auto& t : root.at("targets")) {
            StoneTargetDef target;
            target.type = t.value("type", "barrel");
            target.position = readVec3(t.at("pos"));
            target.health = t.value("health", 50.0f);
            target.score = t.value("score", 500.0f);
            level.targets.push_back(target);
        }
    }

    core::Log::info("Stone level '{}': {} blocks, {} stacks, {} targets",
                    level.name, level.structures.size(), level.stacks.size(), level.targets.size());
    return level;
}

} // namespace engine::world

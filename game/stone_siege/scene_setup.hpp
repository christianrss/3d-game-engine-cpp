#pragma once

#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/math/types.hpp"
#include "engine/physics/physics_world.hpp"
#include "engine/world/stone_level.hpp"

#include <string>

namespace game::stone_siege {

struct StoneSceneContext {
    engine::ecs::Entity player{};
    engine::ecs::Entity scoreEntity{};
    engine::physics::BodyId playerBody = engine::physics::kInvalidBody;
    engine::physics::BodyId groundBody = engine::physics::kInvalidBody;
    std::string currentLevelPath;
    int levelIndex = 0;
};

void registerStoneComponents(engine::ecs::World& world);
void clearStoneScene(engine::ecs::World& world, engine::physics::PhysicsWorld& physics,
                     StoneSceneContext& ctx);
void setupStoneLevel(engine::ecs::World& world, engine::physics::PhysicsWorld& physics,
                     engine::math::Camera& camera, const engine::world::StoneLevel& level,
                     StoneSceneContext& out);

[[nodiscard]] std::string levelPathForIndex(int index);

} // namespace game::stone_siege

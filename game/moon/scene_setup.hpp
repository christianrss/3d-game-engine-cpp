#pragma once

#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/physics/physics_world.hpp"

namespace game::moon {

/// Configura entidades do vertical slice Moon Ops.
struct MoonSceneContext {
    engine::ecs::Entity player;
    engine::ecs::Entity lander;
    engine::ecs::Entity earthOrbit;
    engine::ecs::Entity moonSurface;
    engine::physics::BodyId playerBody = engine::physics::kInvalidBody;
};

void setupMoonScene(engine::ecs::World& world, engine::physics::PhysicsWorld& physics,
                    engine::math::Camera& camera, MoonSceneContext& ctx);

} // namespace game::moon

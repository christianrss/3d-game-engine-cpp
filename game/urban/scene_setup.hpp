#pragma once

#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/physics/physics_world.hpp"
#include "engine/world/city_map.hpp"

namespace game::urban {

struct UrbanSceneContext {
    engine::ecs::Entity player{};
    engine::ecs::Entity playerVehicle{};
    engine::physics::BodyId playerBody = 0;
    engine::physics::BodyId groundBody = 0;
};

void setupUrbanScene(engine::ecs::World& world, engine::physics::PhysicsWorld& physics,
                     engine::math::Camera& camera, const engine::world::CityLayout& layout,
                     UrbanSceneContext& out);

} // namespace game::urban

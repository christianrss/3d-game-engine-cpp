#pragma once

#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/physics/physics_world.hpp"
#include "engine/platform/input.hpp"

namespace engine::ecs::systems {

class UrbanVehicleSystem : public ISystem {
public:
    UrbanVehicleSystem(platform::InputMap& input, physics::PhysicsWorld& physics, math::Camera& camera,
                       physics::BodyId playerBody, ecs::Entity& playerEntity, ecs::Entity& playerVehicle);

    void update(World& world, float dt) override;
    void syncCamera(World& world);

private:
    platform::InputMap& m_input;
    physics::PhysicsWorld& m_physics;
    math::Camera& m_camera;
    physics::BodyId m_playerBody;
    ecs::Entity& m_playerEntity;
    ecs::Entity& m_playerVehicle;
};

} // namespace engine::ecs::systems

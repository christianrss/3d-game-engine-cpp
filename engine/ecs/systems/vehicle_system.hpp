#pragma once

#include "engine/ecs/world.hpp"
#include "engine/platform/input.hpp"
#include "engine/physics/physics_world.hpp"

namespace engine::ecs::systems {

/// Controle de foguetes/naves + entrar/sair.
class VehicleSystem final : public ISystem {
public:
    VehicleSystem(platform::InputMap& input, physics::PhysicsWorld& physics);

    void update(World& world, float dt) override;
    void tryInteract(World& world);

private:
    platform::InputMap& m_input;
    physics::PhysicsWorld& m_physics;
    ecs::Entity m_activeVehicle{};
    ecs::Entity m_player{};
};

} // namespace engine::ecs::systems

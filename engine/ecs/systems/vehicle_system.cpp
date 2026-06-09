#include "vehicle_system.hpp"

#include "engine/ecs/components.hpp"
#include "engine/math/orbital.hpp"

namespace engine::ecs::systems {

VehicleSystem::VehicleSystem(platform::InputMap& input, physics::PhysicsWorld& physics)
    : m_input(input)
    , m_physics(physics) {}

void VehicleSystem::update(World& world, float dt) {
    auto& vehicles = world.components<VehicleComponent>();
    auto& transforms = world.components<TransformComponent>();

    for (const EntityId id : vehicles.entities()) {
        auto* vehicle = vehicles.get(id);
        auto* transform = transforms.get(id);
        if (!vehicle || !transform || !vehicle->occupied) continue;

        float thrustInput = 0.0f;
        if (m_input.isActionDown(platform::Action::MoveForward)) thrustInput += 1.0f;
        if (m_input.isActionDown(platform::Action::MoveBackward)) thrustInput -= 0.5f;
        if (m_input.isActionDown(platform::Action::MoveLeft)) vehicle->torque += dt;
        if (m_input.isActionDown(platform::Action::MoveRight)) vehicle->torque -= dt;

        vehicle->thrust = thrustInput * vehicle->maxThrust;
        if (vehicle->fuel > 0.0f && thrustInput > 0.0f) {
            vehicle->fuel -= thrustInput * dt * 0.5f;
            transform->world.position.y += thrustInput * math::kLunarGravity * 3.0f * dt * dt;
        }
    }

    if (m_input.wasActionPressed(platform::Action::Interact)) {
        tryInteract(world);
    }
}

void VehicleSystem::tryInteract(World& world) {
    auto& vehicles = world.components<VehicleComponent>();
    for (const EntityId id : vehicles.entities()) {
        auto* vehicle = vehicles.get(id);
        if (!vehicle) continue;
        vehicle->occupied = !vehicle->occupied;
        break;
    }
}

} // namespace engine::ecs::systems

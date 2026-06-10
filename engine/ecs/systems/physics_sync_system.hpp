#pragma once

#include "engine/ecs/world.hpp"
#include "engine/physics/physics_world.hpp"

namespace engine::ecs::systems {

/// Sincroniza corpos Jolt dinâmicos para TransformComponent.
class PhysicsSyncSystem final : public ISystem {
public:
    explicit PhysicsSyncSystem(physics::PhysicsWorld& physics);

    void update(World& world, float dt) override;

private:
    physics::PhysicsWorld& m_physics;
};

} // namespace engine::ecs::systems

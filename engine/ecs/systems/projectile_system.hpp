#pragma once

#include "engine/ecs/world.hpp"
#include "engine/physics/physics_world.hpp"

namespace engine::ecs::systems {

class ProjectileSystem final : public ISystem {
public:
    explicit ProjectileSystem(physics::PhysicsWorld& physics);
    void update(World& world, float dt) override;

private:
    physics::PhysicsWorld& m_physics;
};

} // namespace engine::ecs::systems

#pragma once

#include "engine/ecs/world.hpp"
#include "engine/physics/physics_world.hpp"

namespace engine::ai {

class TrafficSystem : public ecs::ISystem {
public:
    explicit TrafficSystem(physics::PhysicsWorld& physics) : m_physics(physics) {}
    void update(ecs::World& world, float dt) override;

private:
    physics::PhysicsWorld& m_physics;
};

} // namespace engine::ai

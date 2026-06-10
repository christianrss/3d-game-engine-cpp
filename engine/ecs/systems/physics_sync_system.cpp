#include "physics_sync_system.hpp"

#include "engine/ecs/components.hpp"

namespace engine::ecs::systems {

PhysicsSyncSystem::PhysicsSyncSystem(physics::PhysicsWorld& physics) : m_physics(physics) {}

void PhysicsSyncSystem::update(World& world, float dt) {
    (void)dt;
    auto& rigidBodies = world.components<RigidBodyComponent>();
    auto& transforms = world.components<TransformComponent>();

    for (const EntityId id : rigidBodies.entities()) {
        auto* rb = rigidBodies.get(id);
        auto* transform = transforms.get(id);
        if (!rb || !transform || !rb->syncFromPhysics) continue;
        if (rb->bodyId == physics::kInvalidBody) continue;

        transform->world.position = m_physics.getBodyPosition(rb->bodyId);
        transform->world.rotation = m_physics.getBodyRotation(rb->bodyId);
    }
}

} // namespace engine::ecs::systems

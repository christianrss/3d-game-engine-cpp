#include "projectile_system.hpp"

#include "engine/ecs/components.hpp"
#include "engine/math/orbital.hpp"

#include <vector>

namespace engine::ecs::systems {

ProjectileSystem::ProjectileSystem(physics::PhysicsWorld& physics) : m_physics(physics) {}

void ProjectileSystem::update(World& world, float dt) {
    auto& projectiles = world.components<ProjectileComponent>();
    auto& transforms = world.components<TransformComponent>();

    std::vector<EntityId> toRemove;
    for (const EntityId id : projectiles.entities()) {
        auto* projectile = projectiles.get(id);
        auto* transform = transforms.get(id);
        if (!projectile || !transform) continue;

        projectile->lifetime -= dt;
        math::Vec3 velocity = projectile->direction * projectile->speed;
        velocity.y -= math::kLunarGravity * dt;
        transform->world.position += velocity * dt;
        transform->local.position = transform->world.position;

        if (projectile->lifetime <= 0.0f) {
            toRemove.push_back(id);
        }
    }

    for (EntityId id : toRemove) {
        projectiles.remove(id);
        transforms.remove(id);
    }
}

} // namespace engine::ecs::systems

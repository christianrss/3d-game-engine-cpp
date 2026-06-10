#include "projectile_system.hpp"

#include "engine/audio/audio_system.hpp"
#include "engine/script/lua_vm.hpp"
#include "engine/ecs/components.hpp"
#include "engine/math/orbital.hpp"
#include "engine/math/terrain_height.hpp"
#include "engine/render/vfx/particle_system.hpp"

#include <glm/glm.hpp>
#include <vector>

namespace engine::ecs::systems {

ProjectileSystem::ProjectileSystem(physics::PhysicsWorld& physics, render::vfx::ParticleSystem& particles,
                                   audio::AudioSystem& audio, script::LuaVm* lua)
    : m_physics(physics)
    , m_particles(particles)
    , m_audio(audio)
    , m_lua(lua) {}

void ProjectileSystem::update(World& world, float dt) {
    auto& projectiles = world.components<ProjectileComponent>();
    auto& transforms = world.components<TransformComponent>();
    auto& targets = world.components<TargetComponent>();
    auto& hudStates = world.components<HudStateComponent>();

    EntityId playerId = kInvalidEntity;
    for (const EntityId id : world.components<PlayerTag>().entities()) {
        playerId = id;
        break;
    }

    std::vector<EntityId> toRemove;
    for (const EntityId id : projectiles.entities()) {
        auto* projectile = projectiles.get(id);
        auto* transform = transforms.get(id);
        if (!projectile || !transform) continue;

        const math::Vec3 prevPos = transform->world.position;
        projectile->lifetime -= dt;

        if (!projectile->visualOnly && projectile->speed > 0.0f) {
            math::Vec3 velocity = projectile->direction * projectile->speed;
            if (!projectile->isLaser) {
                velocity.y -= math::kLunarGravity * dt;
            }
            transform->world.position += velocity * dt;
            transform->local.position = transform->world.position;
        }

        bool hit = false;

        if (!projectile->visualOnly) {
            const auto ray = m_physics.castRay(prevPos, projectile->direction,
                                               glm::length(transform->world.position - prevPos) + 0.5f);
            if (ray.hit) {
                transform->world.position = ray.point;
                hit = true;
            }

            if (projectile->fromEnemy && playerId != kInvalidEntity) {
                const auto* playerTransform = transforms.get(playerId);
                if (playerTransform) {
                    const float dist = glm::length(playerTransform->world.position - transform->world.position);
                    if (dist < 1.1f) {
                        hit = true;
                        if (auto* hud = hudStates.get(playerId)) {
                            float remaining = projectile->damage;
                            if (hud->shield > 0.0f) {
                                const float absorbed = std::min(hud->shield, remaining);
                                hud->shield -= absorbed;
                                remaining -= absorbed;
                            }
                            hud->health = std::max(0.0f, hud->health - remaining);
                            hud->shieldRegenDelay = 3.5f;
                            hud->damageFlash = 0.35f;
                        }
                        m_particles.emit(render::vfx::ParticleType::LaserSpark, transform->world.position,
                                         projectile->direction, 8);
                        m_audio.playLaserImpact();
                    }
                }
            } else if (!projectile->fromEnemy) {
                for (const EntityId targetId : targets.entities()) {
                    auto* target = targets.get(targetId);
                    auto* targetTransform = transforms.get(targetId);
                    if (!target || !targetTransform || target->health <= 0.0f) continue;
                    const float dist = glm::length(targetTransform->world.position - transform->world.position);
                    if (dist < 1.4f) {
                        target->health -= projectile->damage;
                        hit = true;
                        if (target->health <= 0.0f) {
                            m_particles.emit(render::vfx::ParticleType::LaserImpact, targetTransform->world.position,
                                             {0.0f, 1.0f, 0.0f}, 24);
                        }
                    }
                }
            }

            const float terrainY = math::sampleTerrainHeight(transform->world.position.x, transform->world.position.z);
            if (transform->world.position.y < terrainY + 0.15f) {
                hit = true;
            }
        }

        if (hit || projectile->lifetime <= 0.0f) {
            if (projectile->isLaser && hit && !projectile->fromEnemy && !projectile->visualOnly) {
                m_particles.emit(render::vfx::ParticleType::LaserSpark, transform->world.position,
                                 projectile->direction, 10);
                m_audio.playLaserImpact();
            }
            toRemove.push_back(id);
        }
    }

    for (EntityId id : toRemove) {
        projectiles.remove(id);
        transforms.remove(id);
    }

    std::vector<EntityId> deadTargets;
    for (const EntityId id : targets.entities()) {
        const auto* target = targets.get(id);
        if (target && target->health <= 0.0f) {
            deadTargets.push_back(id);
        }
    }
    for (EntityId id : deadTargets) {
        targets.remove(id);
        transforms.remove(id);
        world.components<MeshComponent>().remove(id);
        world.components<DroneComponent>().remove(id);
        world.components<EnemyTag>().remove(id);
        if (m_lua) {
            m_lua->callOnDroneDestroyed();
        }
    }
}

} // namespace engine::ecs::systems

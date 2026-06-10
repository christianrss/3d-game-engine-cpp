#include "drone_system.hpp"

#include "engine/audio/audio_system.hpp"
#include "engine/ecs/components.hpp"
#include "engine/math/terrain_height.hpp"
#include "engine/render/vfx/particle_system.hpp"

#include <cmath>
#include <glm/glm.hpp>

namespace engine::ecs::systems {

DroneSystem::DroneSystem(Entity player, render::vfx::ParticleSystem& particles, audio::AudioSystem& audio)
    : m_player(player)
    , m_particles(particles)
    , m_audio(audio) {}

void DroneSystem::update(World& world, float dt) {
    const auto* playerTransform = world.getComponent<TransformComponent>(m_player);
    if (!playerTransform) return;

    const math::Vec3 playerPos = playerTransform->world.position;
    auto& drones = world.components<DroneComponent>();
    auto& transforms = world.components<TransformComponent>();

    for (const EntityId id : drones.entities()) {
        auto* drone = drones.get(id);
        auto* transform = transforms.get(id);
        if (!drone || !transform) continue;

        if (drone->fireCooldown > 0.0f) {
            drone->fireCooldown -= dt;
        }

        const math::Vec3 toPlayer = playerPos - transform->world.position;
        const float distToPlayer = glm::length(toPlayer);
        const math::Vec3 flatToPlayer = math::normalize(math::Vec3(toPlayer.x, 0.0f, toPlayer.z));

        if (distToPlayer < drone->aggroRange) {
            drone->state = distToPlayer < drone->attackRange ? DroneComponent::State::Attack
                                                             : DroneComponent::State::Chase;
        } else {
            drone->state = DroneComponent::State::Patrol;
        }

        math::Vec3 desiredPos = transform->world.position;
        const float groundY = math::sampleTerrainHeight(transform->world.position.x, transform->world.position.z);
        const float hoverY = groundY + drone->hoverHeight + std::sin(drone->orbitPhase * 1.7f) * 0.35f;

        switch (drone->state) {
        case DroneComponent::State::Patrol: {
            drone->orbitPhase += dt * 0.45f;
            const float angle = drone->orbitPhase;
            desiredPos.x = drone->patrolCenter.x + std::cos(angle) * drone->patrolRadius;
            desiredPos.z = drone->patrolCenter.z + std::sin(angle) * drone->patrolRadius;
            desiredPos.y = hoverY;
            break;
        }
        case DroneComponent::State::Chase: {
            desiredPos = transform->world.position + flatToPlayer * (drone->moveSpeed * dt);
            desiredPos.y = hoverY + 0.6f;
            break;
        }
        case DroneComponent::State::Attack: {
            const math::Vec3 strafe{flatToPlayer.z, 0.0f, -flatToPlayer.x};
            desiredPos = transform->world.position + strafe * (drone->moveSpeed * 0.6f * dt);
            desiredPos.y = hoverY + 0.3f;

            if (drone->fireCooldown <= 0.0f) {
                drone->fireCooldown = 1.4f;
                math::Vec3 dir = math::normalize(playerPos + math::Vec3(0.0f, 1.2f, 0.0f)
                                                 - transform->world.position);
                const math::Vec3 muzzle = transform->world.position + dir * 0.9f;

                Entity projectile = world.create();
                world.addComponent<ProjectileComponent>(projectile, ProjectileComponent{
                    .speed = 55.0f,
                    .lifetime = 2.0f,
                    .damage = 12.0f,
                    .direction = dir,
                    .isLaser = true,
                    .beamLength = 1.6f,
                    .fromEnemy = true,
                });
                world.addComponent<TransformComponent>(projectile, TransformComponent{
                    .world = {.position = muzzle},
                });
                m_particles.emit(render::vfx::ParticleType::LaserMuzzle, muzzle, dir, 4);
                m_audio.playLaserShot();
            }
            break;
        }
        }

        transform->world.position = glm::mix(transform->world.position, desiredPos, std::min(1.0f, dt * 4.0f));
        transform->local.position = transform->world.position;

        if (std::sin(drone->orbitPhase * 9.0f) > 0.92f) {
            m_particles.emit(render::vfx::ParticleType::LaserMuzzle, transform->world.position + math::Vec3(0.0f, 0.35f, 0.0f),
                             {0.0f, 0.1f, 0.0f}, 1);
        }

        if (glm::length(flatToPlayer) > 0.01f) {
            const float yaw = std::atan2(flatToPlayer.x, flatToPlayer.z);
            transform->world.rotation = glm::angleAxis(yaw, math::Vec3(0.0f, 1.0f, 0.0f));
        }
    }
}

} // namespace engine::ecs::systems

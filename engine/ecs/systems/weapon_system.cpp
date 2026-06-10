#include "weapon_system.hpp"

#include "engine/audio/audio_system.hpp"
#include "engine/ecs/components.hpp"
#include "engine/ecs/entity.hpp"
#include "engine/math/terrain_height.hpp"
#include "engine/render/vfx/particle_system.hpp"

#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <random>

using engine::ecs::Entity;

namespace engine::ecs::systems {

namespace {

float rayTerrainHit(const math::Vec3& origin, const math::Vec3& dir, float maxDist) {
    for (float t = 0.2f; t < maxDist; t += 0.35f) {
        const math::Vec3 p = origin + dir * t;
        if (p.y <= math::sampleTerrainHeight(p.x, p.z) + 0.14f) {
            return t;
        }
    }
    return maxDist;
}

float raySphereHit(const math::Vec3& origin, const math::Vec3& dir, const math::Vec3& center, float radius) {
    const math::Vec3 oc = origin - center;
    const float b = glm::dot(oc, dir);
    const float c = glm::dot(oc, oc) - radius * radius;
    const float disc = b * b - c;
    if (disc < 0.0f) return -1.0f;
    const float t = -b - std::sqrt(disc);
    return t >= 0.0f ? t : -1.0f;
}

} // namespace

WeaponSystem::WeaponSystem(platform::InputMap& input, math::Camera& camera,
                           render::vfx::ParticleSystem& particles, audio::AudioSystem& audio)
    : m_input(input)
    , m_camera(camera)
    , m_particles(particles)
    , m_audio(audio) {}

void WeaponSystem::update(World& world, float dt) {
    auto& weapons = world.components<WeaponComponent>();
    auto& viewmodels = world.components<ViewModelComponent>();
    auto& targets = world.components<TargetComponent>();
    auto& transforms = world.components<TransformComponent>();

    for (const EntityId id : weapons.entities()) {
        auto* weapon = weapons.get(id);
        if (!weapon) continue;

        if (weapon->cooldown > 0.0f) {
            weapon->cooldown -= dt;
        }

        if (m_input.wasActionPressed(platform::Action::Reload) && weapon->ammo < weapon->magazineSize) {
            weapon->ammo = weapon->magazineSize;
            m_audio.playReload();
            for (const EntityId vmId : viewmodels.entities()) {
                if (auto* vm = viewmodels.get(vmId)) {
                    vm->currentAnimation = vm->animationReload;
                    vm->animationTime = 0.0f;
                }
            }
        }

        if (m_input.isActionDown(platform::Action::Fire) && weapon->cooldown <= 0.0f && weapon->ammo > 0) {
            weapon->ammo--;
            weapon->cooldown = 1.0f / weapon->fireRate;

            static std::mt19937 spreadRng{77};
            std::uniform_real_distribution<float> spreadDist(-weapon->spread, weapon->spread);
            math::Vec3 direction = math::normalize(m_camera.forward());
            direction.x += spreadDist(spreadRng);
            direction.y += spreadDist(spreadRng);
            direction.z += spreadDist(spreadRng);
            direction = math::normalize(direction);

            const math::Vec3 muzzle = m_camera.position + direction * 0.58f;
            constexpr float maxRange = 120.0f;
            float hitDist = rayTerrainHit(muzzle, direction, maxRange);
            EntityId hitTarget = kInvalidEntity;

            for (const EntityId targetId : targets.entities()) {
                auto* target = targets.get(targetId);
                const auto* targetTransform = transforms.get(targetId);
                if (!target || !targetTransform || target->health <= 0.0f) continue;
                const float t = raySphereHit(muzzle, direction, targetTransform->world.position, 1.35f);
                if (t > 0.0f && t < hitDist) {
                    hitDist = t;
                    hitTarget = targetId;
                }
            }

            if (hitTarget != kInvalidEntity) {
                if (auto* target = targets.get(hitTarget)) {
                    target->health -= weapon->isLaser ? 40.0f : 25.0f;
                    if (auto* hud = world.components<HudStateComponent>().get(id)) {
                        hud->hitMarkerFlash = 0.18f;
                    }
                    const auto* hitTransform = transforms.get(hitTarget);
                    if (target->health <= 0.0f && hitTransform) {
                        m_particles.emit(render::vfx::ParticleType::LaserImpact, hitTransform->world.position,
                                         {0.0f, 1.0f, 0.0f}, 28);
                    } else if (hitTransform) {
                        m_particles.emit(render::vfx::ParticleType::LaserSpark, hitTransform->world.position,
                                         direction, 12);
                        m_audio.playLaserImpact();
                    }
                }
            } else {
                const math::Vec3 impact = muzzle + direction * hitDist;
                m_particles.emit(render::vfx::ParticleType::LaserSpark, impact, direction, 8);
                m_audio.playLaserImpact();
            }

            Entity projectile = world.create();
            world.addComponent<ProjectileComponent>(projectile, ProjectileComponent{
                .speed = 0.0f,
                .lifetime = weapon->isLaser ? 0.07f : 0.15f,
                .damage = 0.0f,
                .direction = direction,
                .isLaser = weapon->isLaser,
                .beamLength = std::max(0.5f, hitDist),
                .visualOnly = true,
            });
            world.addComponent<TransformComponent>(projectile, TransformComponent{
                .world = {.position = muzzle},
            });

            if (weapon->isLaser) {
                m_particles.emit(render::vfx::ParticleType::LaserMuzzle, muzzle, direction, 10);
                m_audio.playLaserShot();
            } else {
                m_particles.emit(render::vfx::ParticleType::MuzzleFlash, muzzle, direction, 6);
                m_audio.playGunshot();
            }

            for (const EntityId vmId : viewmodels.entities()) {
                if (auto* vm = viewmodels.get(vmId)) {
                    vm->currentAnimation = vm->animationFire;
                    vm->animationTime = 0.0f;
                    vm->recoilKick = weapon->recoil;
                }
            }

            m_camera.rotate(0.0f, weapon->recoil * 0.03f);
        }
    }
    (void)dt;
}

} // namespace engine::ecs::systems

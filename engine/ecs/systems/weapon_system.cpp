#include "weapon_system.hpp"

#include "engine/ecs/components.hpp"
#include "engine/ecs/entity.hpp"

using engine::ecs::Entity;

namespace engine::ecs::systems {

WeaponSystem::WeaponSystem(platform::InputMap& input, math::Camera& camera)
    : m_input(input)
    , m_camera(camera) {}

void WeaponSystem::update(World& world, float dt) {
    auto& weapons = world.components<WeaponComponent>();
    auto& viewmodels = world.components<ViewModelComponent>();
    auto& transforms = world.components<TransformComponent>();

    for (const EntityId id : weapons.entities()) {
        auto* weapon = weapons.get(id);
        if (!weapon) continue;

        if (weapon->cooldown > 0.0f) {
            weapon->cooldown -= dt;
        }

        if (m_input.wasActionPressed(platform::Action::Reload) && weapon->ammo < weapon->magazineSize) {
            weapon->ammo = weapon->magazineSize;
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

            const math::Vec3 direction = math::normalize(m_camera.forward());
            Entity projectile = world.create();
            world.addComponent<ProjectileComponent>(projectile, ProjectileComponent{
                .speed = 200.0f,
                .lifetime = 3.0f,
                .damage = 25.0f,
                .direction = direction,
            });
            world.addComponent<TransformComponent>(projectile, TransformComponent{
                .world = {.position = m_camera.position + direction * 0.5f},
            });

            for (const EntityId vmId : viewmodels.entities()) {
                if (auto* vm = viewmodels.get(vmId)) {
                    vm->currentAnimation = vm->animationFire;
                    vm->animationTime = 0.0f;
                }
            }
            (void)transforms;
        }
    }
}

} // namespace engine::ecs::systems

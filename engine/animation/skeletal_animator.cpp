#include "skeletal_animator.hpp"

#include "engine/ecs/components.hpp"

#include <algorithm>
#include <cmath>

namespace engine::animation {

void SkeletalAnimator::update(ecs::World& world, float dt) {
    auto& viewmodels = world.components<ecs::ViewModelComponent>();
    auto& controllers = world.components<ecs::CharacterControllerComponent>();

    float bobPhase = 0.0f;
    bool isMoving = false;
    if (!controllers.data().empty()) {
        bobPhase = controllers.data().front().bobPhase;
        isMoving = controllers.data().front().isMoving;
    }

    for (const ecs::EntityId id : viewmodels.entities()) {
        auto* vm = viewmodels.get(id);
        if (!vm) continue;

        vm->animationTime += dt;
        vm->recoilKick = std::max(0.0f, vm->recoilKick - dt * 3.5f);
        vm->swayRoll *= 0.85f;
        vm->swayPitch *= 0.85f;

        if ((vm->currentAnimation == vm->animationFire || vm->currentAnimation == "laser_fire")
            && vm->animationTime > 0.12f) {
            vm->currentAnimation = vm->animationIdle;
            vm->animationTime = 0.0f;
        }
        if (vm->currentAnimation == vm->animationReload && vm->animationTime > 0.9f) {
            vm->currentAnimation = vm->animationIdle;
            vm->animationTime = 0.0f;
        }

        const float t = vm->animationTime;
        const bool firing = vm->currentAnimation == vm->animationFire
                         || vm->currentAnimation == "laser_fire";
        const bool reloading = vm->currentAnimation == vm->animationReload;

        const float idleBobY = std::sin(bobPhase) * (isMoving ? 0.018f : 0.006f);
        const float idleBobX = std::cos(bobPhase * 0.5f) * (isMoving ? 0.01f : 0.003f);
        const float idleTilt = std::sin(bobPhase * 0.35f) * 0.012f;

        if (firing) {
            const float kick = std::exp(-t * 14.0f);
            vm->animOffset = {kick * 0.04f, kick * 0.02f, kick * 0.12f};
            vm->animRotation = {kick * -0.18f, kick * 0.04f, kick * 0.06f};
        } else if (reloading) {
            const float phase = std::min(t / 0.9f, 1.0f);
            const float dip = std::sin(phase * 3.14159265f);
            vm->animOffset = {-0.06f * dip, -0.04f * dip, 0.08f * dip};
            vm->animRotation = {0.22f * dip, -0.35f * dip, 0.12f * dip};
        } else {
            vm->animOffset = {idleBobX, idleBobY, 0.0f};
            vm->animRotation = {idleTilt, 0.0f, idleBobX * 0.4f};
        }
        (void)id;
    }
}

} // namespace engine::animation

#include "skeletal_animator.hpp"

namespace engine::animation {

void SkeletalAnimator::update(ecs::World& world, float dt) {
    auto& viewmodels = world.components<ecs::ViewModelComponent>();
    for (const ecs::EntityId id : viewmodels.entities()) {
        auto* vm = viewmodels.get(id);
        if (!vm || vm->currentAnimation.empty()) continue;
        vm->animationTime += dt;
        // Skinning glTF: amostragem de keyframes aplicada no shader (Fase 5).
    }
}

} // namespace engine::animation

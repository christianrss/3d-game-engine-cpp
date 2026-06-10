#pragma once

#include "engine/ecs/components.hpp"
#include "engine/ecs/world.hpp"
#include "engine/math/cinematic_camera.hpp"
#include "engine/physics/physics_world.hpp"

namespace engine::audio {
class AudioSystem;
}
namespace engine::render::vfx {
class ParticleSystem;
}

namespace engine::ecs::systems {

class StoneThrowSystem;

/// Breaks blocks/targets on high-impulse contacts; spawns debris fragments.
class DestructionSystem final : public ISystem {
public:
    DestructionSystem(physics::PhysicsWorld& physics, math::CinematicCamera& cinematic,
                      audio::AudioSystem& audio, render::vfx::ParticleSystem& particles,
                      StoneThrowSystem& throwSystem);

    void update(World& world, float dt) override;

private:
    void breakBlock(World& world, EntityId blockId, const math::Vec3& impactPoint, float impulse);
    void breakTarget(World& world, EntityId targetId, const math::Vec3& impactPoint);
    void spawnFragments(World& world, const math::Vec3& center, const math::Vec3& halfExtents,
                        ecs::BlockMaterial material, float impulse);
    void handleExplosion(World& world, EntityId stoneId, const math::Vec3& center, float damage);
    void handleSplitStone(World& world, EntityId stoneId, const math::Vec3& center, float impulse);
    [[nodiscard]] EntityId findEntityByBody(World& world, physics::BodyId bodyId) const;

    physics::PhysicsWorld& m_physics;
    math::CinematicCamera& m_cinematic;
    audio::AudioSystem& m_audio;
    render::vfx::ParticleSystem& m_particles;
    StoneThrowSystem& m_throwSystem;
    int m_dynamicBodyCount = 0;
};

[[nodiscard]] float materialBreakThreshold(ecs::BlockMaterial material);
[[nodiscard]] int materialScoreValue(ecs::BlockMaterial material);

} // namespace engine::ecs::systems

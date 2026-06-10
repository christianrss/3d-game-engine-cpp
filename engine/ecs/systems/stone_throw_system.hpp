#pragma once

#include "engine/ecs/components.hpp"
#include "engine/ecs/entity.hpp"
#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/math/cinematic_camera.hpp"
#include "engine/math/types.hpp"
#include "engine/physics/physics_world.hpp"
#include "engine/platform/input.hpp"

#include <vector>

namespace engine::audio {
class AudioSystem;
}
namespace engine::render::vfx {
class ParticleSystem;
}

namespace engine::ecs::systems {

struct StoneTypeDef {
    StoneType type;
    float mass;
    float radius;
    float damage;
    float breakThreshold;
    float minForce;
    float maxForce;
    const char* meshPath;
    bool splitOnImpact;
    bool explosive;
};

/// FPS stone throwing: charge, aim, release with Jolt physics.
class StoneThrowSystem final : public ISystem {
public:
    StoneThrowSystem(platform::InputMap& input, physics::PhysicsWorld& physics, math::Camera& camera,
                     math::CinematicCamera& cinematic, audio::AudioSystem& audio,
                     render::vfx::ParticleSystem& particles, Entity playerEntity);

    void update(World& world, float dt) override;

    [[nodiscard]] Entity activeStoneEntity() const { return m_activeStone; }
    [[nodiscard]] bool hasActiveStone() const { return m_activeStone.id != 0; }
    [[nodiscard]] const std::vector<math::Vec3>& trajectoryPreview() const { return m_trajectoryPoints; }

private:
    void selectStoneType(World& world, int typeIndex);
    void spawnStone(World& world, float force);
    void updateTrajectoryPreview(const math::Camera& camera, float force);
    [[nodiscard]] const StoneTypeDef& currentDef(World& world) const;

    platform::InputMap& m_input;
    physics::PhysicsWorld& m_physics;
    math::Camera& m_camera;
    math::CinematicCamera& m_cinematic;
    audio::AudioSystem& m_audio;
    render::vfx::ParticleSystem& m_particles;
    Entity m_playerEntity{};
    Entity m_activeStone{};
    float m_chargeTime = 0.0f;
    bool m_wasCharging = false;
    std::vector<math::Vec3> m_trajectoryPoints;
};

[[nodiscard]] const StoneTypeDef& getStoneTypeDef(StoneType type);

} // namespace engine::ecs::systems

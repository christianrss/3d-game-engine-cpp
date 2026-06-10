#pragma once

#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/physics/physics_world.hpp"
#include "engine/platform/input.hpp"

namespace engine::audio {
class AudioSystem;
}
namespace engine::render::vfx {
class ParticleSystem;
}

namespace engine::ecs::systems {

/// Controller FPS com gravidade lunar.
class CharacterSystem final : public ISystem {
public:
    CharacterSystem(platform::InputMap& input, physics::PhysicsWorld& physics, math::Camera& camera,
                    physics::BodyId playerBody, audio::AudioSystem& audio,
                    render::vfx::ParticleSystem& particles);

    void update(World& world, float dt) override;
    void syncFromPhysics(World& world);

private:
    platform::InputMap& m_input;
    physics::PhysicsWorld& m_physics;
    math::Camera& m_camera;
    physics::BodyId m_playerBody = physics::kInvalidBody;
    audio::AudioSystem& m_audio;
    render::vfx::ParticleSystem& m_particles;
};

} // namespace engine::ecs::systems

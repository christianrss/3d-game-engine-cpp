#pragma once

#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/platform/input.hpp"

namespace engine::audio {
class AudioSystem;
}
namespace engine::render::vfx {
class ParticleSystem;
}

namespace engine::ecs::systems {

class WeaponSystem final : public ISystem {
public:
    WeaponSystem(platform::InputMap& input, math::Camera& camera, render::vfx::ParticleSystem& particles,
                 audio::AudioSystem& audio);
    void update(World& world, float dt) override;

private:
    platform::InputMap& m_input;
    math::Camera& m_camera;
    render::vfx::ParticleSystem& m_particles;
    audio::AudioSystem& m_audio;
};

} // namespace engine::ecs::systems

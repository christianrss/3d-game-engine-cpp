#pragma once

#include "engine/ecs/entity.hpp"
#include "engine/ecs/world.hpp"

namespace engine::audio {
class AudioSystem;
}
namespace engine::render::vfx {
class ParticleSystem;
}

namespace engine::ecs::systems {

class DroneSystem final : public ISystem {
public:
    DroneSystem(Entity player, render::vfx::ParticleSystem& particles, audio::AudioSystem& audio);
    void update(World& world, float dt) override;

private:
    Entity m_player;
    render::vfx::ParticleSystem& m_particles;
    audio::AudioSystem& m_audio;
};

} // namespace engine::ecs::systems

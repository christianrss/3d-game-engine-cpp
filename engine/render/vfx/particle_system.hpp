#pragma once

#include "engine/math/types.hpp"
#include "engine/render/rhi/device.hpp"

#include <vector>

namespace engine::render::vfx {

enum class ParticleType { RocketExhaust, Dust, Smoke, MuzzleFlash };

struct Particle {
    math::Vec3 position;
    math::Vec3 velocity;
    float lifetime;
    float size;
    math::Vec4 color;
};

/// @brief Partículas GPU — fumaça de propulsor e poeira lunar.
class ParticleSystem {
public:
    explicit ParticleSystem(rhi::IDevice& device, std::size_t maxParticles = 4096);

    void emit(ParticleType type, const math::Vec3& position, const math::Vec3& velocity, uint32_t count);
    void update(float dt);
    void render();

private:
    rhi::IDevice& m_device;
    std::vector<Particle> m_particles;
    std::size_t m_maxParticles;
};

} // namespace engine::render::vfx

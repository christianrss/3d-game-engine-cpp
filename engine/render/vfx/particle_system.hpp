#pragma once

#include "engine/math/types.hpp"
#include "engine/render/rhi/buffer.hpp"
#include "engine/render/rhi/device.hpp"
#include "engine/render/rhi/pipeline.hpp"

#include <vector>

namespace engine::render::vfx {

enum class ParticleType {
    RocketExhaust,
    Dust,
    Smoke,
    MuzzleFlash,
    LaserMuzzle,
    LaserSpark,
    LaserImpact,
    RockDust,
    RockDebris,
    StoneTrail,
};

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
    void render(const math::Mat4& viewProjection, const math::Vec3& cameraPos);

private:
    rhi::IDevice& m_device;
    std::vector<Particle> m_particles;
    std::size_t m_maxParticles;
    rhi::PipelinePtr m_pipeline;
    rhi::BufferPtr m_ubo;
    uintptr_t m_vao = 0;
    uintptr_t m_vbo = 0;
};

} // namespace engine::render::vfx

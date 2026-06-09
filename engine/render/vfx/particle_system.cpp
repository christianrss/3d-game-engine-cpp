#include "particle_system.hpp"

#include <algorithm>
#include <random>

namespace engine::render::vfx {

namespace {
std::mt19937& rng() {
    static std::mt19937 gen{42};
    return gen;
}
}

ParticleSystem::ParticleSystem(rhi::IDevice& device, std::size_t maxParticles)
    : m_device(device)
    , m_maxParticles(maxParticles) {
    m_particles.reserve(maxParticles);
}

void ParticleSystem::emit(ParticleType type, const math::Vec3& position, const math::Vec3& velocity, uint32_t count) {
    std::uniform_real_distribution<float> jitter(-0.5f, 0.5f);
    for (uint32_t i = 0; i < count && m_particles.size() < m_maxParticles; ++i) {
        Particle p;
        p.position = position;
        p.velocity = velocity + math::Vec3(jitter(rng()), jitter(rng()), jitter(rng()));
        p.lifetime = 1.5f;
        p.size = 0.2f;
        switch (type) {
        case ParticleType::RocketExhaust: p.color = {1.0f, 0.6f, 0.2f, 0.8f}; break;
        case ParticleType::Dust: p.color = {0.6f, 0.55f, 0.5f, 0.5f}; break;
        case ParticleType::Smoke: p.color = {0.4f, 0.4f, 0.4f, 0.6f}; break;
        case ParticleType::MuzzleFlash: p.color = {1.0f, 0.9f, 0.5f, 1.0f}; p.lifetime = 0.05f; break;
        }
        m_particles.push_back(p);
    }
}

void ParticleSystem::update(float dt) {
    for (auto& p : m_particles) {
        p.velocity.y -= 0.3f * dt;
        p.position += p.velocity * dt;
        p.lifetime -= dt;
        p.color.a = std::max(0.0f, p.lifetime);
    }
    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(), [](const Particle& p) { return p.lifetime <= 0.0f; }),
        m_particles.end());
}

void ParticleSystem::render() {
    (void)m_device;
    // Billboard instancing no pass de transparência.
}

} // namespace engine::render::vfx

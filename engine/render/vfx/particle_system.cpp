#include "particle_system.hpp"

#include "../shaders/sources.hpp"

#include <algorithm>
#include <random>

#if ENGINE_BACKEND_OPENGL
#include <glad/glad.h>
#endif

namespace engine::render::vfx {

namespace {

struct ParticleVert {
    float px, py, pz;
    float size;
    float r, g, b, a;
};

struct ParticleUBO {
    math::Mat4 viewProjection;
    math::Vec3 cameraPos;
    float pad;
};

rhi::ShaderModuleDesc makeGlslModule(const char* source, rhi::ShaderStage stage) {
    rhi::ShaderModuleDesc desc;
    desc.stage = stage;
    desc.bytecode = {reinterpret_cast<const uint8_t*>(source),
                     reinterpret_cast<const uint8_t*>(source) + std::strlen(source)};
    return desc;
}

std::mt19937& rng() {
    static std::mt19937 gen{42};
    return gen;
}

} // namespace

ParticleSystem::ParticleSystem(rhi::IDevice& device, std::size_t maxParticles)
    : m_device(device)
    , m_maxParticles(maxParticles) {
    m_particles.reserve(maxParticles);
    m_ubo = device.createBuffer({.size = sizeof(ParticleUBO), .usage = rhi::BufferUsage::Uniform});

    if (device.backend() == rhi::BackendType::OpenGL) {
        auto vs = device.createShaderModule(makeGlslModule(shaders::kParticleVertGlsl, rhi::ShaderStage::Vertex));
        auto fs = device.createShaderModule(makeGlslModule(shaders::kParticleFragGlsl, rhi::ShaderStage::Fragment));
        rhi::GraphicsPipelineDesc desc;
        desc.vertexShader = std::move(vs);
        desc.fragmentShader = std::move(fs);
        desc.depthTest = false;
        desc.depthWrite = false;
        m_pipeline = device.createGraphicsPipeline(desc);

        GLuint vao = 0;
        GLuint vbo = 0;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, maxParticles * sizeof(ParticleVert), nullptr, GL_DYNAMIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ParticleVert), reinterpret_cast<void*>(0));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(ParticleVert), reinterpret_cast<void*>(12));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(ParticleVert), reinterpret_cast<void*>(16));
        glBindVertexArray(0);
        m_vao = vao;
        m_vbo = vbo;
    }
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
        case ParticleType::LaserMuzzle: p.color = {0.4f, 0.95f, 1.0f, 1.0f}; p.lifetime = 0.08f; p.size = 0.35f; break;
        case ParticleType::LaserSpark: p.color = {0.6f, 1.0f, 1.0f, 0.9f}; p.lifetime = 0.12f; p.size = 0.25f; break;
        case ParticleType::LaserImpact: p.color = {0.3f, 0.85f, 1.0f, 0.8f}; p.lifetime = 0.4f; p.size = 0.5f; break;
        case ParticleType::RockDust: p.color = {0.55f, 0.48f, 0.4f, 0.65f}; p.lifetime = 0.8f; p.size = 0.35f; break;
        case ParticleType::RockDebris: p.color = {0.45f, 0.4f, 0.35f, 0.9f}; p.lifetime = 0.5f; p.size = 0.18f; break;
        case ParticleType::StoneTrail: p.color = {0.7f, 0.65f, 0.6f, 0.35f}; p.lifetime = 0.25f; p.size = 0.12f; break;
        }
        m_particles.push_back(p);
    }
}

void ParticleSystem::update(float dt) {
    for (auto& p : m_particles) {
        if (p.color.g > 0.9f && p.color.b > 0.9f) {
            p.velocity *= 0.92f;
        } else {
            p.velocity.y -= 0.3f * dt;
        }
        p.position += p.velocity * dt;
        p.lifetime -= dt;
        p.color.a = std::max(0.0f, p.lifetime);
    }
    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(), [](const Particle& p) { return p.lifetime <= 0.0f; }),
        m_particles.end());
}

void ParticleSystem::render(const math::Mat4& viewProjection, const math::Vec3& cameraPos) {
    if (!m_pipeline || m_particles.empty()) return;

#if ENGINE_BACKEND_OPENGL
    std::vector<ParticleVert> verts;
    verts.reserve(m_particles.size());
    for (const Particle& p : m_particles) {
        verts.push_back({p.position.x, p.position.y, p.position.z, p.size,
                         p.color.r, p.color.g, p.color.b, p.color.a});
    }

    ParticleUBO ubo{viewProjection, cameraPos, 0.0f};
    m_ubo->upload(&ubo, sizeof(ubo));

    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(m_vbo));
    glBufferSubData(GL_ARRAY_BUFFER, 0, verts.size() * sizeof(ParticleVert), verts.data());
    glBindVertexArray(static_cast<GLuint>(m_vao));

    auto& cmd = m_device.commandBuffer();
    cmd.setPipeline(*m_pipeline);
    cmd.bindUniformBuffer(0, *m_ubo);
    const int pw = m_device.swapchain().width();
    const int ph = m_device.swapchain().height();
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, pw, ph);
    cmd.setViewport({0, 0, static_cast<float>(pw), static_cast<float>(ph)});

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(verts.size()));
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_PROGRAM_POINT_SIZE);
#else
    (void)viewProjection;
    (void)cameraPos;
#endif
}

} // namespace engine::render::vfx

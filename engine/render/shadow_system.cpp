#include "shadow_system.hpp"

#include "scene_renderer.hpp"
#include "shaders/sources.hpp"

#include "engine/core/log.hpp"

#include <cstring>

#include <glm/gtc/matrix_transform.hpp>

#if ENGINE_BACKEND_OPENGL
#include <glad/glad.h>
#endif

namespace engine::render {

namespace {

struct ShadowUBO {
    math::Mat4 lightViewProj0;
    math::Mat4 lightViewProj1;
    math::Vec4 cascadeData;
};

struct ShadowDrawUBO {
    math::Mat4 lightViewProj;
    math::Mat4 model;
};

rhi::ShaderModuleDesc makeGlslModule(const char* source, rhi::ShaderStage stage) {
    rhi::ShaderModuleDesc desc;
    desc.stage = stage;
    desc.bytecode = {reinterpret_cast<const uint8_t*>(source),
                     reinterpret_cast<const uint8_t*>(source) + std::strlen(source)};
    return desc;
}

math::Mat4 makeLightMatrix(const math::Vec3& sunDir, const math::Vec3& focus, float orthoSize) {
    const math::Vec3 lightDir = math::normalize(sunDir);
    const math::Vec3 eye = focus - lightDir * orthoSize * 2.0f;
    const math::Mat4 view = glm::lookAt(eye, focus, math::Vec3(0.0f, 1.0f, 0.0f));
    const math::Mat4 proj = glm::ortho(-orthoSize, orthoSize, -orthoSize, orthoSize, 0.1f, orthoSize * 6.0f);
    return proj * view;
}

} // namespace

ShadowSystem::ShadowSystem(rhi::IDevice& device) : m_device(device) {
    if (device.backend() != rhi::BackendType::OpenGL) return;

    for (int i = 0; i < 2; ++i) {
        m_maps[i] = device.createTexture({
            .width = static_cast<uint32_t>(m_mapSize),
            .height = static_cast<uint32_t>(m_mapSize),
            .format = rhi::Format::D32_SFLOAT,
            .usage = rhi::TextureUsage::DepthStencil | rhi::TextureUsage::Sampled,
        });
    }

    m_shadowUbo = device.createBuffer({.size = sizeof(ShadowUBO), .usage = rhi::BufferUsage::Uniform});
    m_drawUbo = device.createBuffer({.size = sizeof(ShadowDrawUBO), .usage = rhi::BufferUsage::Uniform});

    auto vs = device.createShaderModule(makeGlslModule(shaders::kShadowVertGlsl, rhi::ShaderStage::Vertex));
    auto fs = device.createShaderModule(makeGlslModule(shaders::kShadowFragGlsl, rhi::ShaderStage::Fragment));
    rhi::GraphicsPipelineDesc desc;
    desc.vertexShader = std::move(vs);
    desc.fragmentShader = std::move(fs);
    desc.bindings = {{0, sizeof(Vertex)}};
    desc.attributes = {{0, rhi::Format::R8G8B8A8_UNORM, 0}};
    desc.depthTest = true;
    desc.depthWrite = true;
    m_depthPipeline = device.createGraphicsPipeline(desc);

#if ENGINE_BACKEND_OPENGL
    for (int i = 0; i < 2; ++i) {
        GLuint fbo = 0;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        const GLuint depth = static_cast<GLuint>(m_maps[i]->nativeHandle());
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        m_fbos[i] = fbo;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
#endif

    m_enabled = true;
    core::Log::info("ShadowSystem pronto — 2 cascatas {}x{}", m_mapSize, m_mapSize);
}

void ShadowSystem::update(const math::Camera& camera, const math::Vec3& sunDir, const math::Vec3& focus) {
    (void)camera;
    m_lightViewProj[0] = makeLightMatrix(sunDir, focus, 35.0f);
    m_lightViewProj[1] = makeLightMatrix(sunDir, focus, 180.0f);
    m_cascadeSplit = 60.0f;
}

void ShadowSystem::renderShadowMaps(SceneRenderer& scene, const ecs::World& world, float time) {
    if (!m_enabled || !m_depthPipeline) return;

#if ENGINE_BACKEND_OPENGL
    glEnable(GL_DEPTH_TEST);
    glCullFace(GL_FRONT);

    for (int cascade = 0; cascade < 2; ++cascade) {
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(m_fbos[cascade]));
        glViewport(0, 0, m_mapSize, m_mapSize);
        glClear(GL_DEPTH_BUFFER_BIT);

        ShadowDrawUBO drawUbo{};
        drawUbo.lightViewProj = m_lightViewProj[cascade];
        m_drawUbo->upload(&drawUbo, sizeof(drawUbo));

        auto& cmd = m_device.commandBuffer();
        cmd.setPipeline(*m_depthPipeline);
        cmd.bindUniformBuffer(0, *m_drawUbo);
        scene.drawWorldShadow(world, drawUbo.lightViewProj, time);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDrawBuffer(GL_BACK);
    glReadBuffer(GL_BACK);
    glCullFace(GL_BACK);
#endif
}

void ShadowSystem::bindForForwardPass() {
    if (!m_enabled) return;

    ShadowUBO ubo{};
    ubo.lightViewProj0 = m_lightViewProj[0];
    ubo.lightViewProj1 = m_lightViewProj[1];
    ubo.cascadeData = {m_cascadeSplit, 1.0f / static_cast<float>(m_mapSize), 1.0f, 0.0f};
    m_shadowUbo->upload(&ubo, sizeof(ubo));

    auto& cmd = m_device.commandBuffer();
    cmd.bindUniformBuffer(7, *m_shadowUbo);
    cmd.bindTexture(4, *m_maps[0]);
    cmd.bindTexture(5, *m_maps[1]);
}

} // namespace engine::render

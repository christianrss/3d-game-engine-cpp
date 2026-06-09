#include "deferred_renderer.hpp"

#include "../shaders/sources.hpp"

#include "engine/assets/texture_loader.hpp"
#include "engine/core/log.hpp"

#include <cstring>

#if ENGINE_BACKEND_OPENGL
#include <glad/glad.h>
#endif

namespace engine::render::passes {

namespace {

struct LightUBO {
    math::Vec3 sunDir;
    float sunIntensity;
    math::Vec3 sunColor;
    float exposure;
    math::Vec3 ambient;
    float pad;
};

rhi::ShaderModuleDesc makeGlslModule(const char* source, rhi::ShaderStage stage) {
    rhi::ShaderModuleDesc desc;
    desc.stage = stage;
    desc.bytecode = {reinterpret_cast<const uint8_t*>(source),
                     reinterpret_cast<const uint8_t*>(source) + std::strlen(source)};
    return desc;
}

} // namespace

DeferredRenderer::DeferredRenderer(rhi::IDevice& device, int width, int height)
    : m_device(device)
    , m_width(width)
    , m_height(height) {
    resize(width, height);

    if (device.backend() == rhi::BackendType::OpenGL) {
        auto vs = device.createShaderModule(makeGlslModule(shaders::kDeferredLightVertGlsl, rhi::ShaderStage::Vertex));
        auto fs = device.createShaderModule(makeGlslModule(shaders::kDeferredLightFragGlsl, rhi::ShaderStage::Fragment));
        rhi::GraphicsPipelineDesc desc;
        desc.vertexShader = std::move(vs);
        desc.fragmentShader = std::move(fs);
        desc.depthTest = false;
        desc.depthWrite = false;
        m_lightPipeline = device.createGraphicsPipeline(desc);
        m_lightUbo = device.createBuffer({.size = sizeof(LightUBO), .usage = rhi::BufferUsage::Uniform});
    }
}

void DeferredRenderer::resize(int width, int height) {
    m_width = width;
    m_height = height;
    m_gbuffer.albedo = m_device.createTexture({
        .width = static_cast<uint32_t>(width),
        .height = static_cast<uint32_t>(height),
        .format = rhi::Format::R8G8B8A8_UNORM,
        .usage = rhi::TextureUsage::RenderTarget | rhi::TextureUsage::Sampled,
    });
    m_gbuffer.normal = m_device.createTexture({
        .width = static_cast<uint32_t>(width),
        .height = static_cast<uint32_t>(height),
        .format = rhi::Format::R8G8B8A8_UNORM,
        .usage = rhi::TextureUsage::RenderTarget | rhi::TextureUsage::Sampled,
    });
    m_gbuffer.material = m_device.createTexture({
        .width = static_cast<uint32_t>(width),
        .height = static_cast<uint32_t>(height),
        .format = rhi::Format::R8G8B8A8_UNORM,
        .usage = rhi::TextureUsage::RenderTarget | rhi::TextureUsage::Sampled,
    });
    m_gbuffer.depth = m_device.createTexture({
        .width = static_cast<uint32_t>(width),
        .height = static_cast<uint32_t>(height),
        .format = rhi::Format::D32_SFLOAT,
        .usage = rhi::TextureUsage::DepthStencil | rhi::TextureUsage::RenderTarget,
    });
    rebuildFramebuffer();
}

void DeferredRenderer::rebuildFramebuffer() {
#if ENGINE_BACKEND_OPENGL
    if (m_framebuffer != 0) {
        GLuint fbo = static_cast<GLuint>(m_framebuffer);
        glDeleteFramebuffers(1, &fbo);
        m_framebuffer = 0;
    }

    GLuint fbo = 0;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    const GLuint albedo = static_cast<GLuint>(m_gbuffer.albedo->nativeHandle());
    const GLuint normal = static_cast<GLuint>(m_gbuffer.normal->nativeHandle());
    const GLuint material = static_cast<GLuint>(m_gbuffer.material->nativeHandle());
    const GLuint depth = static_cast<GLuint>(m_gbuffer.depth->nativeHandle());

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, albedo, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, normal, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, material, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);

    const GLenum bufs[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
    glDrawBuffers(3, bufs);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        core::Log::error("G-Buffer FBO incompleto");
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    m_framebuffer = fbo;
#endif
}

void DeferredRenderer::beginGBufferPass(const rhi::ClearColor& color) {
#if ENGINE_BACKEND_OPENGL
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(m_framebuffer));
    glViewport(0, 0, m_width, m_height);
    glClearColor(color.r, color.g, color.b, color.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
#else
    rhi::ClearDepth depth{};
    m_device.commandBuffer().beginRenderPass(color, &depth);
#endif
}

void DeferredRenderer::endGBufferPass() {
#if ENGINE_BACKEND_OPENGL
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
#else
    m_device.commandBuffer().endRenderPass();
#endif
}

void DeferredRenderer::lightingPass(const math::Mat4& invViewProj, const DirectionalLight& sun, float exposure) {
    (void)invViewProj;
#if ENGINE_BACKEND_OPENGL
    if (!m_lightPipeline || !m_lightUbo) return;

    LightUBO ubo{
        .sunDir = math::normalize(sun.direction),
        .sunIntensity = sun.intensity,
        .sunColor = sun.color,
        .exposure = exposure,
        .ambient = m_iblAmbient,
    };
    m_lightUbo->upload(&ubo, sizeof(ubo));

    auto& cmd = m_device.commandBuffer();
    cmd.setViewport({0.0f, 0.0f, static_cast<float>(m_width), static_cast<float>(m_height)});
    cmd.setPipeline(*m_lightPipeline);
    cmd.bindUniformBuffer(0, *m_lightUbo);
    cmd.bindTexture(0, *m_gbuffer.albedo);
    cmd.bindTexture(1, *m_gbuffer.normal);
    cmd.bindTexture(2, *m_gbuffer.material);
    cmd.bindTexture(3, *m_gbuffer.depth);
    glDrawArrays(GL_TRIANGLES, 0, 3);
#else
    (void)sun;
    (void)exposure;
#endif
}

void DeferredRenderer::applyIbl(const std::string& hdriPath) {
    m_iblPath = hdriPath;
    m_iblAmbient = assets::loadHdrAmbientColor(hdriPath);
    core::Log::info("IBL configurado: {}", hdriPath);
}

} // namespace engine::render::passes

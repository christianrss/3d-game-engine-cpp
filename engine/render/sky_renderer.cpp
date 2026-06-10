#include "sky_renderer.hpp"

#include "shaders/sources.hpp"

#include "engine/assets/texture_loader.hpp"
#include "engine/core/log.hpp"

#if ENGINE_BACKEND_OPENGL
#include <glad/glad.h>
#endif

namespace engine::render {

namespace {

struct SkyUBO {
    math::Mat4 viewProjection;
    math::Vec3 cameraPos;
    float time;
};

rhi::ShaderModuleDesc makeGlslModule(const char* source, rhi::ShaderStage stage) {
    rhi::ShaderModuleDesc desc;
    desc.stage = stage;
    desc.bytecode = {reinterpret_cast<const uint8_t*>(source),
                     reinterpret_cast<const uint8_t*>(source) + std::strlen(source)};
    return desc;
}

} // namespace

SkyRenderer::SkyRenderer(rhi::IDevice& device) : m_device(device) {
    m_sphere = createSphere(device, 500.0f, 48, 32);
    m_ubo = device.createBuffer({.size = sizeof(SkyUBO), .usage = rhi::BufferUsage::Uniform});
    m_fallbackSky = createSolidTexture(device, 1, 1, 1, 1);

    if (device.backend() == rhi::BackendType::OpenGL) {
        auto vs = device.createShaderModule(makeGlslModule(shaders::kSkyVertGlsl, rhi::ShaderStage::Vertex));
        auto fs = device.createShaderModule(makeGlslModule(shaders::kSkyFragGlsl, rhi::ShaderStage::Fragment));
        rhi::GraphicsPipelineDesc desc;
        desc.vertexShader = std::move(vs);
        desc.fragmentShader = std::move(fs);
        desc.bindings = {{0, sizeof(Vertex)}};
        desc.attributes = {{0, rhi::Format::R8G8B8A8_UNORM, 0}};
        desc.depthTest = true;
        desc.depthWrite = false;
        m_pipeline = device.createGraphicsPipeline(desc);
    }
    core::Log::info("SkyRenderer pronto");
}

void SkyRenderer::loadHdrSky(const std::string& hdrPath) {
    m_hdrSky = assets::loadHdrEquirect(m_device, hdrPath);
}

void SkyRenderer::draw(const math::Camera& camera, const math::Mat4& viewProjection, float time) {
    if (!m_pipeline) return;

#if ENGINE_BACKEND_OPENGL
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    glCullFace(GL_FRONT);
#endif

    SkyUBO ubo{viewProjection, camera.position, time};
    m_ubo->upload(&ubo, sizeof(ubo));

    auto& cmd = m_device.commandBuffer();
    cmd.setPipeline(*m_pipeline);
    cmd.bindUniformBuffer(1, *m_ubo);
    cmd.bindTexture(0, m_hdrSky ? *m_hdrSky : *m_fallbackSky);
    cmd.setVertexBuffer(0, *m_sphere.vertexBuffer);
    cmd.setIndexBuffer(*m_sphere.indexBuffer);
    cmd.drawIndexed(m_sphere.indexCount);

#if ENGINE_BACKEND_OPENGL
    glCullFace(GL_BACK);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
#endif
}

} // namespace engine::render

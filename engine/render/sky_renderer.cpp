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
    math::Vec3 sunDir;
    float blendNight;
};

rhi::ShaderModuleDesc makeGlslModule(const char* source, rhi::ShaderStage stage) {
    rhi::ShaderModuleDesc desc;
    desc.stage = stage;
    desc.bytecode = {reinterpret_cast<const uint8_t*>(source),
                     reinterpret_cast<const uint8_t*>(source) + std::strlen(source)};
    return desc;
}

rhi::PipelinePtr buildSkyPipeline(rhi::IDevice& device, const char* fragSource) {
    auto vs = device.createShaderModule(makeGlslModule(shaders::kSkyVertGlsl, rhi::ShaderStage::Vertex));
    auto fs = device.createShaderModule(makeGlslModule(fragSource, rhi::ShaderStage::Fragment));
    rhi::GraphicsPipelineDesc desc;
    desc.vertexShader = std::move(vs);
    desc.fragmentShader = std::move(fs);
    desc.bindings = {{0, sizeof(Vertex)}};
    desc.attributes = {{0, rhi::Format::R8G8B8A8_UNORM, 0}};
    desc.depthTest = true;
    desc.depthWrite = false;
    return device.createGraphicsPipeline(desc);
}

} // namespace

SkyRenderer::SkyRenderer(rhi::IDevice& device) : m_device(device) {
    m_sphere = createSphere(device, 500.0f, 48, 32);
    m_ubo = device.createBuffer({.size = sizeof(SkyUBO), .usage = rhi::BufferUsage::Uniform});
    m_fallbackSky = createSolidTexture(device, 1, 1, 1, 1);

    if (device.backend() == rhi::BackendType::OpenGL) {
        m_lunarPipeline = buildSkyPipeline(device, shaders::kSkyFragGlsl);
        m_urbanPipeline = buildSkyPipeline(device, shaders::kUrbanSkyFragGlsl);
    }
    core::Log::info("SkyRenderer pronto");
}

void SkyRenderer::loadHdrSky(const std::string& hdrPath) {
    m_hdrSky = assets::loadHdrEquirect(m_device, hdrPath);
}

void SkyRenderer::setStyle(SkyStyle style) {
    m_style = style;
}

void SkyRenderer::setAtmosphere(const math::Vec3& sunDir, float blendNight) {
    m_sunDir = sunDir;
    m_blendNight = blendNight;
}

void SkyRenderer::draw(const math::Camera& camera, const math::Mat4& viewProjection, float time) {
    rhi::IPipeline* pipeline = nullptr;
    if (m_style == SkyStyle::Urban) {
        pipeline = m_urbanPipeline.get();
    } else {
        pipeline = m_lunarPipeline.get();
    }
    if (!pipeline) return;

#if ENGINE_BACKEND_OPENGL
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    glCullFace(GL_FRONT);
#endif

    SkyUBO ubo{viewProjection, camera.position, time, m_sunDir, m_blendNight};
    m_ubo->upload(&ubo, sizeof(ubo));

    auto& cmd = m_device.commandBuffer();
    cmd.setPipeline(*pipeline);
    cmd.bindUniformBuffer(1, *m_ubo);
    if (m_style == SkyStyle::Lunar) {
        cmd.bindTexture(0, m_hdrSky ? *m_hdrSky : *m_fallbackSky);
    }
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

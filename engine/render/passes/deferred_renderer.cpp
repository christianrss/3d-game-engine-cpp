#include "deferred_renderer.hpp"

#include "engine/core/log.hpp"

namespace engine::render::passes {

DeferredRenderer::DeferredRenderer(rhi::IDevice& device, int width, int height)
    : m_device(device)
    , m_width(width)
    , m_height(height) {
    resize(width, height);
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
}

void DeferredRenderer::beginGBufferPass(const rhi::ClearColor& color) {
    rhi::ClearDepth depth{};
    m_device.commandBuffer().beginRenderPass(color, &depth);
}

void DeferredRenderer::endGBufferPass() {
    m_device.commandBuffer().endRenderPass();
}

void DeferredRenderer::lightingPass(const math::Mat4& invViewProj, const DirectionalLight& sun) {
    (void)invViewProj;
    (void)sun;
    // Pass de lighting fullscreen: integrado ao backend no polish final.
}

void DeferredRenderer::applyIbl(const std::string& hdriPath) {
    m_iblPath = hdriPath;
    core::Log::info("IBL configurado: {}", hdriPath);
}

} // namespace engine::render::passes

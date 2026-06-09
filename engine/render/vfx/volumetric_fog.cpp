#include "volumetric_fog.hpp"

namespace engine::render::vfx {

VolumetricFog::VolumetricFog(rhi::IDevice& device, int width, int height)
    : m_device(device) {
    m_froxelGrid = device.createTexture({
        .width = static_cast<uint32_t>(width / 4),
        .height = static_cast<uint32_t>(height / 4),
        .format = rhi::Format::R8G8B8A8_UNORM,
        .usage = rhi::TextureUsage::RenderTarget | rhi::TextureUsage::Sampled,
    });
}

void VolumetricFog::setSettings(const FogSettings& settings) {
    m_settings = settings;
}

void VolumetricFog::render(const math::Mat4& invViewProj) {
    (void)invViewProj;
    // Integração volumétrica no composite final.
}

} // namespace engine::render::vfx

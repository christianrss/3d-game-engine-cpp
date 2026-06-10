#pragma once

#include "primitives.hpp"
#include "rhi/device.hpp"
#include "rhi/pipeline.hpp"
#include "rhi/texture.hpp"

#include "engine/math/camera.hpp"
#include "engine/math/types.hpp"

#include <string>

namespace engine::render {

enum class SkyStyle {
    Lunar,
    Urban,
};

class SkyRenderer {
public:
    explicit SkyRenderer(rhi::IDevice& device);
    void loadHdrSky(const std::string& hdrPath);
    void setStyle(SkyStyle style);
    void setAtmosphere(const math::Vec3& sunDir, float blendNight);
    void draw(const math::Camera& camera, const math::Mat4& viewProjection, float time);

private:
    rhi::IDevice& m_device;
    MeshPrimitive m_sphere;
    rhi::PipelinePtr m_lunarPipeline;
    rhi::PipelinePtr m_urbanPipeline;
    rhi::BufferPtr m_ubo;
    rhi::TexturePtr m_hdrSky;
    rhi::TexturePtr m_fallbackSky;
    SkyStyle m_style = SkyStyle::Lunar;
    math::Vec3 m_sunDir{0.4f, 0.8f, 0.2f};
    float m_blendNight = 0.0f;
};

} // namespace engine::render

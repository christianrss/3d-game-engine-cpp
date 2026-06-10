#pragma once

#include "primitives.hpp"
#include "rhi/device.hpp"
#include "rhi/pipeline.hpp"
#include "rhi/texture.hpp"

#include "engine/math/camera.hpp"

#include <string>

namespace engine::render {

class SkyRenderer {
public:
    explicit SkyRenderer(rhi::IDevice& device);
    void loadHdrSky(const std::string& hdrPath);
    void draw(const math::Camera& camera, const math::Mat4& viewProjection, float time);

private:
    rhi::IDevice& m_device;
    MeshPrimitive m_sphere;
    rhi::PipelinePtr m_pipeline;
    rhi::BufferPtr m_ubo;
    rhi::TexturePtr m_hdrSky;
    rhi::TexturePtr m_fallbackSky;
};

} // namespace engine::render

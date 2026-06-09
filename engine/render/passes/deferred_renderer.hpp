#pragma once

#include "engine/math/types.hpp"
#include "engine/render/rhi/device.hpp"
#include "engine/render/rhi/pipeline.hpp"

namespace engine::render::passes {

struct GBuffer {
    rhi::TexturePtr albedo;
    rhi::TexturePtr normal;
    rhi::TexturePtr material;
    rhi::TexturePtr depth;
};

struct DirectionalLight {
    math::Vec3 direction{0.4f, 0.8f, 0.2f};
    math::Vec3 color{3.0f, 3.0f, 2.8f};
    float intensity = 1.0f;
};

class DeferredRenderer {
public:
    explicit DeferredRenderer(rhi::IDevice& device, int width, int height);

    void resize(int width, int height);
    void beginGBufferPass(const rhi::ClearColor& color);
    void endGBufferPass();
    void lightingPass(const math::Mat4& invViewProj, const DirectionalLight& sun, float exposure = 1.1f);
    void applyIbl(const std::string& hdriPath);

    [[nodiscard]] GBuffer& gbuffer() { return m_gbuffer; }

private:
    void rebuildFramebuffer();

    rhi::IDevice& m_device;
    GBuffer m_gbuffer;
    rhi::PipelinePtr m_lightPipeline;
    rhi::BufferPtr m_lightUbo;
    int m_width;
    int m_height;
    std::string m_iblPath;
    math::Vec3 m_iblAmbient{0.03f, 0.035f, 0.05f};
    uintptr_t m_framebuffer = 0;
};

} // namespace engine::render::passes

#pragma once

/// @brief Pipeline deferred PBR: G-Buffer + lighting Cook-Torrance.
/// Ver docs/pt-BR/03-rhi.md

#include "engine/math/types.hpp"
#include "engine/render/rhi/device.hpp"

namespace engine::render::passes {

struct GBuffer {
    rhi::TexturePtr albedo;
    rhi::TexturePtr normal;
    rhi::TexturePtr material; // roughness + metallic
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
    void lightingPass(const math::Mat4& invViewProj, const DirectionalLight& sun);
    void applyIbl(const std::string& hdriPath);

    [[nodiscard]] GBuffer& gbuffer() { return m_gbuffer; }

private:
    rhi::IDevice& m_device;
    GBuffer m_gbuffer;
    int m_width;
    int m_height;
    std::string m_iblPath;
};

} // namespace engine::render::passes

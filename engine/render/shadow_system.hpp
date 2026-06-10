#pragma once

#include "rhi/device.hpp"
#include "rhi/pipeline.hpp"
#include "rhi/texture.hpp"

#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/math/types.hpp"

namespace engine::render {

class SceneRenderer;

/// Sombras direcionais com 2 cascatas (CSM simplificado).
class ShadowSystem {
public:
    explicit ShadowSystem(rhi::IDevice& device);

    void update(const math::Camera& camera, const math::Vec3& sunDir, const math::Vec3& focus);
    void renderShadowMaps(SceneRenderer& scene, const ecs::World& world, float time);
    void bindForForwardPass();

    [[nodiscard]] bool enabled() const { return m_enabled; }

private:
    rhi::IDevice& m_device;
    rhi::TexturePtr m_maps[2];
    rhi::BufferPtr m_shadowUbo;
    rhi::BufferPtr m_drawUbo;
    rhi::PipelinePtr m_depthPipeline;
    math::Mat4 m_lightViewProj[2]{};
    float m_cascadeSplit = 60.0f;
    bool m_enabled = false;
    uintptr_t m_fbos[2]{};
    int m_mapSize = 1024;
};

} // namespace engine::render

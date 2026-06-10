#pragma once

#include "mesh_cache.hpp"
#include "rhi/device.hpp"
#include "rhi/pipeline.hpp"

#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/math/types.hpp"

namespace engine::render {

enum class SceneRenderPass {
    Forward,
    GBuffer,
};

class SceneRenderer {
public:
    explicit SceneRenderer(rhi::IDevice& device);
    ~SceneRenderer();

    void drawWorld(const ecs::World& world, const math::Mat4& viewProjection,
                   const math::Camera& camera, float time, SceneRenderPass pass = SceneRenderPass::Forward);
    void drawProjectiles(const ecs::World& world, const math::Mat4& viewProjection,
                         const math::Camera& camera, float time);
    void drawLasers(const ecs::World& world, const math::Mat4& viewProjection,
                    const math::Camera& camera, float time);
    void drawViewModel(const ecs::World& world, ecs::Entity player,
                       const math::Mat4& viewProjection, const math::Camera& camera, float time);

    void setLighting(const math::Vec3& sunDir, const math::Vec3& sunColor, float intensity,
                     const math::Vec3& ambient, float exposure, float fogDensity = 0.0f);
    void drawWorldShadow(const ecs::World& world, const math::Mat4& lightViewProj, float time);

private:
    void drawMesh(const CachedMesh& mesh, const math::Mat4& model, const math::Mat4& viewProjection,
                  const math::Vec3& cameraPos, float time, SceneRenderPass pass,
                  const math::Vec4& tint, float metallic, float roughness, float emissive = 0.0f);

    rhi::IDevice& m_device;
    MeshCache m_cache;
    rhi::PipelinePtr m_forwardPipeline;
    rhi::PipelinePtr m_laserPipeline;
    rhi::PipelinePtr m_gbufferPipeline;
    rhi::BufferPtr m_frameUbo;
    rhi::BufferPtr m_materialUbo;
    rhi::BufferPtr m_shadowDrawUbo;

    math::Vec3 m_sunDir{0.4f, 0.8f, 0.2f};
    math::Vec3 m_sunColor{3.0f, 3.0f, 2.8f};
    math::Vec3 m_ambient{0.03f, 0.035f, 0.05f};
    float m_sunIntensity = 1.2f;
    float m_exposure = 1.1f;
    float m_fogDensity = 0.0f;
};

} // namespace engine::render

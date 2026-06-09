#pragma once

#include "primitives.hpp"
#include "rhi/device.hpp"
#include "rhi/pipeline.hpp"

#include "engine/math/types.hpp"

namespace engine::render {

/// @brief Renderizador de mesh básico (Fase 2): cubo texturizado rotacionando.
class MeshRenderer {
public:
    explicit MeshRenderer(rhi::IDevice& device);
    ~MeshRenderer();

    void draw(const math::Mat4& viewProjection, const math::Mat4& model,
              const math::Vec3& cameraPos, float time);

private:
    rhi::IDevice& m_device;
    MeshPrimitive m_cube;
    rhi::TexturePtr m_texture;
    rhi::PipelinePtr m_pipeline;
    rhi::BufferPtr m_uniformBuffer;
};

} // namespace engine::render

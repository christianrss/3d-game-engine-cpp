#pragma once

#include "engine/math/types.hpp"
#include "engine/render/rhi/device.hpp"

namespace engine::render::vfx {

struct FogSettings {
    math::Vec3 color{0.6f, 0.65f, 0.7f};
    float density = 0.02f;
    float heightFalloff = 0.1f;
    float startDistance = 10.0f;
};

/// @brief Neblina volumétrica (froxel grid) para poeira lunar e atmosfera espacial.
class VolumetricFog {
public:
    explicit VolumetricFog(rhi::IDevice& device, int width, int height);

    void setSettings(const FogSettings& settings);
    void render(const math::Mat4& invViewProj);

private:
    rhi::IDevice& m_device;
    FogSettings m_settings;
    rhi::TexturePtr m_froxelGrid;
};

} // namespace engine::render::vfx

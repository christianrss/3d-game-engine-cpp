#pragma once

#include "engine/render/rhi/device.hpp"
#include "engine/render/rhi/types.hpp"

namespace engine::render::rt {

/// @brief Ray tracing híbrido (DXR / VK_KHR). OpenGL usa SSR.
struct RayTracingConfig {
    bool reflections = true;
    bool shadows = false;
    uint32_t maxBounces = 1;
};

class RayTracingPass {
public:
    explicit RayTracingPass(rhi::IDevice& device);

    void configure(const RayTracingConfig& config);
    void render();

    [[nodiscard]] bool supported() const { return m_supported; }

private:
    rhi::IDevice& m_device;
    RayTracingConfig m_config;
    bool m_supported = false;
};

} // namespace engine::render::rt

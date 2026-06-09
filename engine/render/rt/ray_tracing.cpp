#include "ray_tracing.hpp"

#include "engine/core/log.hpp"

namespace engine::render::rt {

RayTracingPass::RayTracingPass(rhi::IDevice& device) : m_device(device) {
    switch (device.backend()) {
    case rhi::BackendType::D3D12:
    case rhi::BackendType::Vulkan:
        m_supported = true;
        core::Log::info("Ray tracing híbrido disponível ({})", device.backendName());
        break;
    case rhi::BackendType::OpenGL:
        m_supported = false;
        core::Log::info("OpenGL: ray tracing substituído por SSR + reflection probes");
        break;
    }
}

void RayTracingPass::configure(const RayTracingConfig& config) {
    m_config = config;
}

void RayTracingPass::render() {
    if (!m_supported) return;
    // DXR/VK_KHR: trace rays para reflexos em visor (Fase 6 polish).
}

} // namespace engine::render::rt

#include "factory.hpp"

#include "engine/core/log.hpp"
#include "engine/render/backends/opengl/opengl_device.hpp"
#include "engine/render/backends/vulkan/vulkan_device.hpp"

#if defined(_WIN32)
#include "engine/render/backends/d3d12/d3d12_device.hpp"
#endif

namespace engine::render::rhi {

DevicePtr createDevice(const DeviceDesc& desc) {
    try {
        switch (desc.backend) {
#if defined(_WIN32)
        case BackendType::D3D12:
            return std::make_unique<backends::d3d12::D3D12Device>(desc);
#endif
        case BackendType::Vulkan:
            return std::make_unique<backends::vulkan::VulkanDevice>(desc);
        case BackendType::OpenGL:
            return std::make_unique<backends::opengl::OpenGLDevice>(desc);
        default:
            core::Log::error("Backend desconhecido: {}", backendTypeName(desc.backend));
            return nullptr;
        }
    } catch (const std::exception& ex) {
        core::Log::error("Falha ao criar backend {}: {}", backendTypeName(desc.backend), ex.what());
        return nullptr;
    }
}

} // namespace engine::render::rhi

#pragma once

/// @brief Interface principal do Render Hardware Interface (RHI).
/// Todos os backends (D3D12, Vulkan, OpenGL) implementam este contrato.

#include "buffer.hpp"
#include "command_buffer.hpp"
#include "pipeline.hpp"
#include "shader.hpp"
#include "swapchain.hpp"
#include "texture.hpp"
#include "types.hpp"

#include <memory>

namespace engine::render::rhi {

class IDevice {
public:
    virtual ~IDevice() = default;

    [[nodiscard]] virtual BackendType backend() const = 0;
    [[nodiscard]] virtual const char* backendName() const = 0;

    virtual void resize(int width, int height) = 0;

    virtual void beginFrame() = 0;
    virtual void endFrame() = 0;

    virtual void clear(const ClearColor& color) = 0;
    virtual void present() = 0;

    virtual BufferPtr createBuffer(const BufferDesc& desc) = 0;
    virtual TexturePtr createTexture(const TextureDesc& desc) = 0;
    virtual ShaderModulePtr createShaderModule(const ShaderModuleDesc& desc) = 0;
    virtual PipelinePtr createGraphicsPipeline(const GraphicsPipelineDesc& desc) = 0;

    virtual ICommandBuffer& commandBuffer() = 0;
    virtual ISwapchain& swapchain() = 0;
};

using DevicePtr = std::unique_ptr<IDevice>;

} // namespace engine::render::rhi

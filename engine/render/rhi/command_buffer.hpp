#pragma once

/// @brief Lista de comandos de renderização gravada por frame.

#include "types.hpp"

namespace engine::render::rhi {

class IBuffer;
class IPipeline;
class ITexture;

class ICommandBuffer {
public:
    virtual ~ICommandBuffer() = default;

    virtual void begin() = 0;
    virtual void end() = 0;

    virtual void beginRenderPass(const ClearColor& color, const ClearDepth* depth = nullptr) = 0;
    /// Mantém cor do framebuffer; limpa apenas depth (overlay pós-deferred).
    virtual void beginOverlayPass() = 0;
    virtual void endRenderPass() = 0;

    virtual void setViewport(const Viewport& viewport) = 0;
    virtual void setPipeline(IPipeline& pipeline) = 0;
    virtual void setVertexBuffer(uint32_t binding, IBuffer& buffer, std::size_t offset = 0) = 0;
    virtual void setIndexBuffer(IBuffer& buffer, std::size_t offset = 0) = 0;
    virtual void bindUniformBuffer(uint32_t binding, IBuffer& buffer) = 0;
    virtual void bindTexture(uint32_t binding, ITexture& texture) = 0;
    virtual void draw(uint32_t vertexCount, uint32_t instanceCount = 1, uint32_t firstVertex = 0) = 0;
    virtual void drawIndexed(uint32_t indexCount, uint32_t instanceCount = 1, uint32_t firstIndex = 0) = 0;
};

} // namespace engine::render::rhi

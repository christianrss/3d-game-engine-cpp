#pragma once

/// @brief Abstração de buffer GPU (vértices, índices, uniformes).

#include "types.hpp"

#include <cstddef>
#include <memory>

namespace engine::render::rhi {

struct BufferDesc {
    std::size_t size = 0;
    BufferUsage usage = BufferUsage::None;
    const void* initialData = nullptr;
};

class IBuffer {
public:
    virtual ~IBuffer() = default;
    virtual void upload(const void* data, std::size_t size, std::size_t offset = 0) = 0;
    [[nodiscard]] virtual std::size_t size() const = 0;
};

using BufferPtr = std::unique_ptr<IBuffer>;

} // namespace engine::render::rhi

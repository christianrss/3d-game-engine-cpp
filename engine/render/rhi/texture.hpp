#pragma once

/// @brief Abstração de textura GPU.

#include "types.hpp"

#include <cstdint>
#include <cstddef>
#include <memory>

namespace engine::render::rhi {

struct TextureDesc {
    uint32_t width = 1;
    uint32_t height = 1;
    uint32_t mipLevels = 1;
    Format format = Format::R8G8B8A8_UNORM;
    TextureUsage usage = TextureUsage::Sampled;
    const void* initialData = nullptr;
};

class ITexture {
public:
    virtual ~ITexture() = default;
    [[nodiscard]] virtual uint32_t width() const = 0;
    [[nodiscard]] virtual uint32_t height() const = 0;
    [[nodiscard]] virtual Format format() const = 0;
    [[nodiscard]] virtual uintptr_t nativeHandle() const { return 0; }
};

using TexturePtr = std::unique_ptr<ITexture>;

} // namespace engine::render::rhi

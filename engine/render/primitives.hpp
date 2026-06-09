#pragma once

#include "rhi/buffer.hpp"
#include "rhi/device.hpp"
#include "rhi/texture.hpp"

#include "engine/math/types.hpp"

#include <cstdint>
#include <vector>

namespace engine::render {

struct Vertex {
    math::Vec3 position;
    math::Vec3 normal;
    math::Vec2 texCoord;
};

struct MeshPrimitive {
    rhi::BufferPtr vertexBuffer;
    rhi::BufferPtr indexBuffer;
    uint32_t indexCount = 0;
};

MeshPrimitive createCube(rhi::IDevice& device, float size = 1.0f);
rhi::TexturePtr createCheckerTexture(rhi::IDevice& device, uint32_t size = 256);

} // namespace engine::render

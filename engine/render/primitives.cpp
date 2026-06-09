#include "primitives.hpp"

#include <array>
#include <cmath>

namespace engine::render {

namespace {

Vertex makeVertex(float x, float y, float z, float nx, float ny, float nz, float u, float v) {
    return {{x, y, z}, {nx, ny, nz}, {u, v}};
}

} // namespace

MeshPrimitive createCube(rhi::IDevice& device, float size) {
    const float h = size * 0.5f;
    const std::array<Vertex, 24> vertices = {
        makeVertex(-h, -h, h, 0, 0, 1, 0, 0), makeVertex(h, -h, h, 0, 0, 1, 1, 0),
        makeVertex(h, h, h, 0, 0, 1, 1, 1), makeVertex(-h, h, h, 0, 0, 1, 0, 1),
        makeVertex(h, -h, -h, 0, 0, -1, 0, 0), makeVertex(-h, -h, -h, 0, 0, -1, 1, 0),
        makeVertex(-h, h, -h, 0, 0, -1, 1, 1), makeVertex(h, h, -h, 0, 0, -1, 0, 1),
        makeVertex(-h, -h, -h, -1, 0, 0, 0, 0), makeVertex(-h, -h, h, -1, 0, 0, 1, 0),
        makeVertex(-h, h, h, -1, 0, 0, 1, 1), makeVertex(-h, h, -h, -1, 0, 0, 0, 1),
        makeVertex(h, -h, h, 1, 0, 0, 0, 0), makeVertex(h, -h, -h, 1, 0, 0, 1, 0),
        makeVertex(h, h, -h, 1, 0, 0, 1, 1), makeVertex(h, h, h, 1, 0, 0, 0, 1),
        makeVertex(-h, h, h, 0, 1, 0, 0, 0), makeVertex(h, h, h, 0, 1, 0, 1, 0),
        makeVertex(h, h, -h, 0, 1, 0, 1, 1), makeVertex(-h, h, -h, 0, 1, 0, 0, 1),
        makeVertex(-h, -h, -h, 0, -1, 0, 0, 0), makeVertex(h, -h, -h, 0, -1, 0, 1, 0),
        makeVertex(h, -h, h, 0, -1, 0, 1, 1), makeVertex(-h, -h, h, 0, -1, 0, 0, 1),
    };

    const std::array<uint16_t, 36> indices = {
        0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 8, 9, 10, 10, 11, 8,
        12, 13, 14, 14, 15, 12, 16, 17, 18, 18, 19, 16, 20, 21, 22, 22, 23, 20,
    };

    MeshPrimitive mesh;
    mesh.vertexBuffer = device.createBuffer({
        .size = vertices.size() * sizeof(Vertex),
        .usage = rhi::BufferUsage::Vertex,
        .initialData = vertices.data(),
    });
    mesh.indexBuffer = device.createBuffer({
        .size = indices.size() * sizeof(uint16_t),
        .usage = rhi::BufferUsage::Index,
        .initialData = indices.data(),
    });
    mesh.indexCount = static_cast<uint32_t>(indices.size());
    return mesh;
}

rhi::TexturePtr createCheckerTexture(rhi::IDevice& device, uint32_t size) {
    std::vector<uint8_t> pixels(size * size * 4);
    const uint32_t cell = size / 8;
    for (uint32_t y = 0; y < size; ++y) {
        for (uint32_t x = 0; x < size; ++x) {
            const bool white = ((x / cell) + (y / cell)) % 2 == 0;
            const uint8_t c = white ? 220 : 40;
            const std::size_t i = (y * size + x) * 4;
            pixels[i + 0] = c;
            pixels[i + 1] = c;
            pixels[i + 2] = c;
            pixels[i + 3] = 255;
        }
    }

    return device.createTexture({
        .width = size,
        .height = size,
        .format = rhi::Format::R8G8B8A8_UNORM,
        .usage = rhi::TextureUsage::Sampled,
        .initialData = pixels.data(),
    });
}

} // namespace engine::render

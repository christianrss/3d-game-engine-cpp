#pragma once

#include "rhi/buffer.hpp"
#include "rhi/device.hpp"
#include "rhi/texture.hpp"

#include "engine/math/types.hpp"

#include <cstdint>
#include <span>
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

MeshPrimitive createMeshFromCpu(rhi::IDevice& device, std::span<const Vertex> vertices,
                                std::span<const uint32_t> indices);
MeshPrimitive createCube(rhi::IDevice& device, float size = 1.0f);
MeshPrimitive createPlane(rhi::IDevice& device, float width, float depth, uint32_t subdivisions = 32);
MeshPrimitive createSphere(rhi::IDevice& device, float radius, uint32_t segments = 24, uint32_t rings = 16);
MeshPrimitive createLanderProxy(rhi::IDevice& device);
MeshPrimitive createFpsArmWeapon(rhi::IDevice& device);
MeshPrimitive createLaserRifle(rhi::IDevice& device);
MeshPrimitive createLaserBolt(rhi::IDevice& device);
MeshPrimitive createDroneTarget(rhi::IDevice& device);
MeshPrimitive createHostileDrone(rhi::IDevice& device);
MeshPrimitive createRockBoulder(rhi::IDevice& device);
MeshPrimitive createRelayTower(rhi::IDevice& device);

rhi::TexturePtr createCheckerTexture(rhi::IDevice& device, uint32_t size = 256);
rhi::TexturePtr createSolidTexture(rhi::IDevice& device, uint8_t r, uint8_t g, uint8_t b, uint32_t size = 4);

} // namespace engine::render

#include "primitives.hpp"

#include "engine/math/terrain_height.hpp"

#include <array>
#include <cmath>
#include <numbers>

namespace engine::render {

namespace {

Vertex makeVertex(float x, float y, float z, float nx, float ny, float nz, float u, float v) {
    return {{x, y, z}, {nx, ny, nz}, {u, v}};
}

MeshPrimitive uploadMesh(rhi::IDevice& device, std::span<const Vertex> vertices,
                         std::span<const uint32_t> indices) {
    MeshPrimitive mesh;
    mesh.vertexBuffer = device.createBuffer({
        .size = vertices.size_bytes(),
        .usage = rhi::BufferUsage::Vertex,
        .initialData = vertices.data(),
    });
    mesh.indexBuffer = device.createBuffer({
        .size = indices.size_bytes(),
        .usage = rhi::BufferUsage::Index,
        .initialData = indices.data(),
    });
    mesh.indexCount = static_cast<uint32_t>(indices.size());
    return mesh;
}

} // namespace

MeshPrimitive createMeshFromCpu(rhi::IDevice& device, std::span<const Vertex> vertices,
                                std::span<const uint32_t> indices) {
    return uploadMesh(device, vertices, indices);
}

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

    const std::array<uint32_t, 36> indices = {
        0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 8, 9, 10, 10, 11, 8,
        12, 13, 14, 14, 15, 12, 16, 17, 18, 18, 19, 16, 20, 21, 22, 22, 23, 20,
    };

    return uploadMesh(device, vertices, indices);
}

MeshPrimitive createPlane(rhi::IDevice& device, float width, float depth, uint32_t subdivisions) {
    const uint32_t vertsPerSide = subdivisions + 1;
    std::vector<Vertex> vertices(vertsPerSide * vertsPerSide);
    std::vector<uint32_t> indices;
    indices.reserve(subdivisions * subdivisions * 6);

    const float halfW = width * 0.5f;
    const float halfD = depth * 0.5f;

    for (uint32_t z = 0; z < vertsPerSide; ++z) {
        for (uint32_t x = 0; x < vertsPerSide; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(subdivisions);
            const float v = static_cast<float>(z) / static_cast<float>(subdivisions);
            const float px = -halfW + u * width;
            const float pz = -halfD + v * depth;
            const float noise = math::sampleTerrainHeight(px, pz);
            vertices[z * vertsPerSide + x] = makeVertex(px, noise, pz, 0.0f, 1.0f, 0.0f, u * 16.0f, v * 16.0f);
        }
    }

    const float cellW = width / static_cast<float>(subdivisions);
    const float cellD = depth / static_cast<float>(subdivisions);
    for (uint32_t z = 0; z < vertsPerSide; ++z) {
        for (uint32_t x = 0; x < vertsPerSide; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(subdivisions);
            const float v = static_cast<float>(z) / static_cast<float>(subdivisions);
            const float px = -halfW + u * width;
            const float pz = -halfD + v * depth;
            const float hL = math::sampleTerrainHeight(px - cellW, pz);
            const float hR = math::sampleTerrainHeight(px + cellW, pz);
            const float hD = math::sampleTerrainHeight(px, pz - cellD);
            const float hU = math::sampleTerrainHeight(px, pz + cellD);
            const math::Vec3 normal = math::normalize(math::Vec3(hL - hR, 2.0f, hD - hU));
            Vertex& vert = vertices[z * vertsPerSide + x];
            vert.normal = normal;
        }
    }

    for (uint32_t z = 0; z < subdivisions; ++z) {
        for (uint32_t x = 0; x < subdivisions; ++x) {
            const uint32_t i0 = z * vertsPerSide + x;
            const uint32_t i1 = i0 + 1;
            const uint32_t i2 = i0 + vertsPerSide;
            const uint32_t i3 = i2 + 1;
            indices.push_back(i0);
            indices.push_back(i2);
            indices.push_back(i1);
            indices.push_back(i1);
            indices.push_back(i2);
            indices.push_back(i3);
        }
    }

    return uploadMesh(device, vertices, indices);
}

MeshPrimitive createSphere(rhi::IDevice& device, float radius, uint32_t segments, uint32_t rings) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    vertices.reserve((rings + 1) * (segments + 1));

    for (uint32_t ring = 0; ring <= rings; ++ring) {
        const float v = static_cast<float>(ring) / static_cast<float>(rings);
        const float phi = v * std::numbers::pi_v<float>;
        for (uint32_t seg = 0; seg <= segments; ++seg) {
            const float u = static_cast<float>(seg) / static_cast<float>(segments);
            const float theta = u * 2.0f * std::numbers::pi_v<float>;
            const float x = std::sin(phi) * std::cos(theta);
            const float y = std::cos(phi);
            const float z = std::sin(phi) * std::sin(theta);
            vertices.push_back(makeVertex(x * radius, y * radius, z * radius, x, y, z, u, v));
        }
    }

    for (uint32_t ring = 0; ring < rings; ++ring) {
        for (uint32_t seg = 0; seg < segments; ++seg) {
            const uint32_t i0 = ring * (segments + 1) + seg;
            const uint32_t i1 = i0 + 1;
            const uint32_t i2 = i0 + segments + 1;
            const uint32_t i3 = i2 + 1;
            indices.push_back(i0);
            indices.push_back(i2);
            indices.push_back(i1);
            indices.push_back(i1);
            indices.push_back(i2);
            indices.push_back(i3);
        }
    }

    return uploadMesh(device, vertices, indices);
}

MeshPrimitive createLanderProxy(rhi::IDevice& device) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    auto addBox = [&](float cx, float cy, float cz, float sx, float sy, float sz) {
        const uint32_t base = static_cast<uint32_t>(vertices.size());
        const float hx = sx * 0.5f;
        const float hy = sy * 0.5f;
        const float hz = sz * 0.5f;
        const std::array<Vertex, 8> box = {
            makeVertex(cx - hx, cy - hy, cz + hz, 0, 0, 1, 0, 0),
            makeVertex(cx + hx, cy - hy, cz + hz, 0, 0, 1, 1, 0),
            makeVertex(cx + hx, cy + hy, cz + hz, 0, 0, 1, 1, 1),
            makeVertex(cx - hx, cy + hy, cz + hz, 0, 0, 1, 0, 1),
            makeVertex(cx + hx, cy - hy, cz - hz, 0, 0, -1, 0, 0),
            makeVertex(cx - hx, cy - hy, cz - hz, 0, 0, -1, 1, 0),
            makeVertex(cx - hx, cy + hy, cz - hz, 0, 0, -1, 1, 1),
            makeVertex(cx + hx, cy + hy, cz - hz, 0, 0, -1, 0, 1),
        };
        vertices.insert(vertices.end(), box.begin(), box.end());
        const std::array<uint32_t, 36> cubeIdx = {
            0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 3, 2, 7, 7, 6, 3,
            0, 4, 1, 1, 4, 5, 1, 5, 2, 2, 5, 6, 0, 3, 4, 4, 3, 6,
        };
        for (uint32_t idx : cubeIdx) {
            indices.push_back(base + idx);
        }
    };

    addBox(0.0f, 1.0f, 0.0f, 3.0f, 1.2f, 3.0f);
    addBox(0.0f, 2.4f, 0.0f, 1.2f, 1.6f, 1.2f);
    addBox(-1.8f, 0.4f, 0.0f, 0.4f, 0.8f, 2.0f);
    addBox(1.8f, 0.4f, 0.0f, 0.4f, 0.8f, 2.0f);

    return uploadMesh(device, vertices, indices);
}

MeshPrimitive createFpsArmWeapon(rhi::IDevice& device) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    auto addBox = [&](float cx, float cy, float cz, float sx, float sy, float sz) {
        const uint32_t base = static_cast<uint32_t>(vertices.size());
        const float hx = sx * 0.5f;
        const float hy = sy * 0.5f;
        const float hz = sz * 0.5f;
        const std::array<Vertex, 8> box = {
            makeVertex(cx - hx, cy - hy, cz + hz, 0, 0, 1, 0, 0),
            makeVertex(cx + hx, cy - hy, cz + hz, 0, 0, 1, 1, 0),
            makeVertex(cx + hx, cy + hy, cz + hz, 0, 0, 1, 1, 1),
            makeVertex(cx - hx, cy + hy, cz + hz, 0, 0, 1, 0, 1),
            makeVertex(cx + hx, cy - hy, cz - hz, 0, 0, -1, 0, 0),
            makeVertex(cx - hx, cy - hy, cz - hz, 0, 0, -1, 1, 0),
            makeVertex(cx - hx, cy + hy, cz - hz, 0, 0, -1, 1, 1),
            makeVertex(cx + hx, cy + hy, cz - hz, 0, 0, -1, 0, 1),
        };
        vertices.insert(vertices.end(), box.begin(), box.end());
        const std::array<uint32_t, 36> cubeIdx = {
            0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 3, 2, 7, 7, 6, 3,
            0, 4, 1, 1, 4, 5, 1, 5, 2, 2, 5, 6, 0, 3, 4, 4, 3, 6,
        };
        for (uint32_t idx : cubeIdx) {
            indices.push_back(base + idx);
        }
    };

    addBox(0.08f, -0.12f, -0.05f, 0.14f, 0.38f, 0.14f);
    addBox(0.10f, -0.34f, -0.02f, 0.10f, 0.12f, 0.10f);
    addBox(0.28f, -0.08f, -0.42f, 0.50f, 0.12f, 0.08f);
    addBox(0.52f, -0.06f, -0.42f, 0.18f, 0.14f, 0.10f);
    addBox(0.30f, -0.02f, -0.28f, 0.08f, 0.06f, 0.22f);
    addBox(0.14f, -0.04f, -0.18f, 0.06f, 0.08f, 0.06f);

    return uploadMesh(device, vertices, indices);
}

MeshPrimitive createLaserRifle(rhi::IDevice& device) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    auto addBox = [&](float cx, float cy, float cz, float sx, float sy, float sz) {
        const uint32_t base = static_cast<uint32_t>(vertices.size());
        const float hx = sx * 0.5f;
        const float hy = sy * 0.5f;
        const float hz = sz * 0.5f;
        const std::array<Vertex, 8> box = {
            makeVertex(cx - hx, cy - hy, cz + hz, 0, 0, 1, 0, 0),
            makeVertex(cx + hx, cy - hy, cz + hz, 0, 0, 1, 1, 0),
            makeVertex(cx + hx, cy + hy, cz + hz, 0, 0, 1, 1, 1),
            makeVertex(cx - hx, cy + hy, cz + hz, 0, 0, 1, 0, 1),
            makeVertex(cx + hx, cy - hy, cz - hz, 0, 0, -1, 0, 0),
            makeVertex(cx - hx, cy - hy, cz - hz, 0, 0, -1, 1, 0),
            makeVertex(cx - hx, cy + hy, cz - hz, 0, 0, -1, 1, 1),
            makeVertex(cx + hx, cy + hy, cz - hz, 0, 0, -1, 0, 1),
        };
        vertices.insert(vertices.end(), box.begin(), box.end());
        const std::array<uint32_t, 36> cubeIdx = {
            0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 3, 2, 7, 7, 6, 3,
            0, 4, 1, 1, 4, 5, 1, 5, 2, 2, 5, 6, 0, 3, 4, 4, 3, 6,
        };
        for (uint32_t idx : cubeIdx) indices.push_back(base + idx);
    };

    addBox(0.06f, -0.14f, -0.04f, 0.12f, 0.36f, 0.12f);
    addBox(0.08f, -0.36f, 0.0f, 0.09f, 0.10f, 0.09f);
    addBox(0.22f, -0.06f, -0.38f, 0.42f, 0.10f, 0.07f);
    addBox(0.46f, -0.05f, -0.38f, 0.14f, 0.12f, 0.09f);
    addBox(0.58f, -0.04f, -0.38f, 0.06f, 0.08f, 0.06f);
    addBox(0.28f, -0.01f, -0.24f, 0.05f, 0.05f, 0.18f);
    addBox(0.12f, -0.02f, -0.14f, 0.05f, 0.07f, 0.05f);
    addBox(0.34f, -0.03f, -0.44f, 0.10f, 0.04f, 0.02f);
    addBox(0.18f, 0.02f, -0.30f, 0.04f, 0.03f, 0.12f);

    return uploadMesh(device, vertices, indices);
}

MeshPrimitive createLaserBolt(rhi::IDevice& device) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    const float w = 0.04f;
    const float h = 0.04f;
    const float len = 2.5f;
    const std::array<Vertex, 8> box = {
        makeVertex(-w, -h, 0.0f, 0, 0, 1, 0, 0),
        makeVertex(w, -h, 0.0f, 0, 0, 1, 1, 0),
        makeVertex(w, h, 0.0f, 0, 0, 1, 1, 1),
        makeVertex(-w, h, 0.0f, 0, 0, 1, 0, 1),
        makeVertex(w, -h, len, 0, 0, 1, 0, 0),
        makeVertex(-w, -h, len, 0, 0, 1, 1, 0),
        makeVertex(-w, h, len, 0, 0, 1, 1, 1),
        makeVertex(w, h, len, 0, 0, 1, 0, 1),
    };
    vertices.insert(vertices.end(), box.begin(), box.end());
    const std::array<uint32_t, 36> cubeIdx = {
        0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 3, 2, 7, 7, 6, 3,
        0, 4, 1, 1, 4, 5, 1, 5, 2, 2, 5, 6, 0, 3, 4, 4, 3, 6,
    };
    for (uint32_t idx : cubeIdx) indices.push_back(idx);
    return uploadMesh(device, vertices, indices);
}

MeshPrimitive createDroneTarget(rhi::IDevice& device) {
    return createHostileDrone(device);
}

MeshPrimitive createHostileDrone(rhi::IDevice& device) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    auto addBox = [&](float cx, float cy, float cz, float sx, float sy, float sz) {
        const uint32_t base = static_cast<uint32_t>(vertices.size());
        const float hx = sx * 0.5f;
        const float hy = sy * 0.5f;
        const float hz = sz * 0.5f;
        const std::array<Vertex, 8> box = {
            makeVertex(cx - hx, cy - hy, cz + hz, 0, 0, 1, 0, 0),
            makeVertex(cx + hx, cy - hy, cz + hz, 0, 0, 1, 1, 0),
            makeVertex(cx + hx, cy + hy, cz + hz, 0, 0, 1, 1, 1),
            makeVertex(cx - hx, cy + hy, cz + hz, 0, 0, 1, 0, 1),
            makeVertex(cx + hx, cy - hy, cz - hz, 0, 0, -1, 0, 0),
            makeVertex(cx - hx, cy - hy, cz - hz, 0, 0, -1, 1, 0),
            makeVertex(cx - hx, cy + hy, cz - hz, 0, 0, -1, 1, 1),
            makeVertex(cx + hx, cy + hy, cz - hz, 0, 0, -1, 0, 1),
        };
        vertices.insert(vertices.end(), box.begin(), box.end());
        const std::array<uint32_t, 36> cubeIdx = {
            0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 3, 2, 7, 7, 6, 3,
            0, 4, 1, 1, 4, 5, 1, 5, 2, 2, 5, 6, 0, 3, 4, 4, 3, 6,
        };
        for (uint32_t idx : cubeIdx) indices.push_back(base + idx);
    };

    addBox(0.0f, 0.0f, 0.0f, 0.55f, 0.22f, 0.55f);
    addBox(0.0f, 0.18f, 0.32f, 0.18f, 0.12f, 0.14f);
    const float arm = 0.72f;
    addBox(arm, 0.08f, arm, 0.42f, 0.05f, 0.08f);
    addBox(-arm, 0.08f, arm, 0.42f, 0.05f, 0.08f);
    addBox(arm, 0.08f, -arm, 0.42f, 0.05f, 0.08f);
    addBox(-arm, 0.08f, -arm, 0.42f, 0.05f, 0.08f);
    addBox(arm, 0.14f, arm, 0.28f, 0.02f, 0.28f);
    addBox(-arm, 0.14f, arm, 0.28f, 0.02f, 0.28f);
    addBox(arm, 0.14f, -arm, 0.28f, 0.02f, 0.28f);
    addBox(-arm, 0.14f, -arm, 0.28f, 0.02f, 0.28f);
    addBox(0.0f, -0.08f, 0.0f, 0.12f, 0.06f, 0.12f);

    return uploadMesh(device, vertices, indices);
}

MeshPrimitive createRockBoulder(rhi::IDevice& device) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    const uint32_t segments = 10;
    const uint32_t rings = 8;
    const float radius = 1.0f;
    for (uint32_t ring = 0; ring <= rings; ++ring) {
        const float v = static_cast<float>(ring) / static_cast<float>(rings);
        const float theta = v * std::numbers::pi_v<float>;
        const float sinT = std::sin(theta);
        const float cosT = std::cos(theta);
        for (uint32_t seg = 0; seg <= segments; ++seg) {
            const float u = static_cast<float>(seg) / static_cast<float>(segments);
            const float phi = u * 2.0f * std::numbers::pi_v<float>;
            const float sinP = std::sin(phi);
            const float cosP = std::cos(phi);
            const float nx = sinT * cosP;
            const float ny = cosT;
            const float nz = sinT * sinP;
            const float deform = 0.75f + 0.25f * std::sin(phi * 2.3f) * std::cos(theta * 1.7f);
            vertices.push_back(makeVertex(nx * radius * deform, ny * radius * 0.65f * deform, nz * radius * deform,
                                          nx, ny, nz, u, v));
        }
    }
    for (uint32_t ring = 0; ring < rings; ++ring) {
        for (uint32_t seg = 0; seg < segments; ++seg) {
            const uint32_t i0 = ring * (segments + 1) + seg;
            const uint32_t i1 = i0 + 1;
            const uint32_t i2 = i0 + segments + 1;
            const uint32_t i3 = i2 + 1;
            indices.push_back(i0);
            indices.push_back(i2);
            indices.push_back(i1);
            indices.push_back(i1);
            indices.push_back(i2);
            indices.push_back(i3);
        }
    }
    return uploadMesh(device, vertices, indices);
}

MeshPrimitive createRelayTower(rhi::IDevice& device) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    auto addBox = [&](float cx, float cy, float cz, float sx, float sy, float sz) {
        const uint32_t base = static_cast<uint32_t>(vertices.size());
        const float hx = sx * 0.5f;
        const float hy = sy * 0.5f;
        const float hz = sz * 0.5f;
        const std::array<Vertex, 8> box = {
            makeVertex(cx - hx, cy - hy, cz + hz, 0, 0, 1, 0, 0),
            makeVertex(cx + hx, cy - hy, cz + hz, 0, 0, 1, 1, 0),
            makeVertex(cx + hx, cy + hy, cz + hz, 0, 0, 1, 1, 1),
            makeVertex(cx - hx, cy + hy, cz + hz, 0, 0, 1, 0, 1),
            makeVertex(cx + hx, cy - hy, cz - hz, 0, 0, -1, 0, 0),
            makeVertex(cx - hx, cy - hy, cz - hz, 0, 0, -1, 1, 0),
            makeVertex(cx - hx, cy + hy, cz - hz, 0, 0, -1, 1, 1),
            makeVertex(cx + hx, cy + hy, cz - hz, 0, 0, -1, 0, 1),
        };
        vertices.insert(vertices.end(), box.begin(), box.end());
        const std::array<uint32_t, 36> cubeIdx = {
            0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 3, 2, 7, 7, 6, 3,
            0, 4, 1, 1, 4, 5, 1, 5, 2, 2, 5, 6, 0, 3, 4, 4, 3, 6,
        };
        for (uint32_t idx : cubeIdx) indices.push_back(base + idx);
    };

    addBox(0.0f, 0.15f, 0.0f, 2.4f, 0.3f, 2.4f);
    addBox(0.0f, 1.8f, 0.0f, 0.35f, 3.6f, 0.35f);
    addBox(0.0f, 3.8f, 0.0f, 1.6f, 0.08f, 1.6f);
    addBox(0.0f, 4.2f, 0.0f, 0.5f, 0.5f, 0.5f);
    addBox(0.55f, 2.6f, 0.0f, 0.08f, 2.2f, 0.08f);
    addBox(-0.55f, 2.6f, 0.0f, 0.08f, 2.2f, 0.08f);
    addBox(0.0f, 2.6f, 0.55f, 0.08f, 2.2f, 0.08f);
    addBox(0.0f, 2.6f, -0.55f, 0.08f, 2.2f, 0.08f);

    return uploadMesh(device, vertices, indices);
}

rhi::TexturePtr createCheckerTexture(rhi::IDevice& device, uint32_t size) {
    std::vector<uint8_t> pixels(size * size * 4);
    const uint32_t cell = std::max(1u, size / 8);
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

rhi::TexturePtr createSolidTexture(rhi::IDevice& device, uint8_t r, uint8_t g, uint8_t b, uint32_t size) {
    std::vector<uint8_t> pixels(size * size * 4, 255);
    for (uint32_t y = 0; y < size; ++y) {
        for (uint32_t x = 0; x < size; ++x) {
            const std::size_t i = (y * size + x) * 4;
            pixels[i + 0] = r;
            pixels[i + 1] = g;
            pixels[i + 2] = b;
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

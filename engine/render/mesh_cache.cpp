#include "mesh_cache.hpp"

#include "engine/assets/gltf_loader.hpp"
#include "engine/assets/material_loader.hpp"
#include "engine/assets/texture_loader.hpp"
#include "engine/core/log.hpp"

#include <filesystem>

namespace engine::render {

namespace {

rhi::TexturePtr loadGltfImage(rhi::IDevice& device, const assets::GltfScene& scene, int imageIndex) {
    if (imageIndex < 0 || imageIndex >= static_cast<int>(scene.images.size())) return {};
    const assets::GltfImage& image = scene.images[imageIndex];
    if (!image.filePath.empty()) return assets::loadTexture2D(device, image.filePath);
    if (!image.rgba.empty()) {
        return assets::uploadTextureRgba(device, image.width, image.height, image.rgba.data());
    }
    return {};
}

void applyDiskMaterial(rhi::IDevice& device, CachedMesh& result, const assets::DiskMaterial& mat) {
    if (!mat.albedo.empty()) result.albedo = assets::loadTexture2D(device, mat.albedo);
    if (!mat.normal.empty()) result.normal = assets::loadTexture2D(device, mat.normal);
    if (!mat.metallicRoughness.empty()) {
        result.metallicRoughness = assets::loadTexture2D(device, mat.metallicRoughness);
    }
    result.metallic = mat.metallic;
    result.roughness = mat.roughness;
}

bool isRealAssetPath(const std::string& meshPath) {
    return meshPath.find("/cc0/") != std::string::npos
        || meshPath.find("\\cc0\\") != std::string::npos
        || meshPath.find("/urban/") != std::string::npos
        || meshPath.find("\\urban\\") != std::string::npos
        || meshPath.find("/stone_siege/") != std::string::npos
        || meshPath.find("\\stone_siege\\") != std::string::npos
        || (meshPath.size() >= 4 && meshPath.ends_with(".glb"));
}

bool tryLoadAssetMesh(CachedMesh& result, rhi::IDevice& device, const std::string& meshPath) {
    if (!isRealAssetPath(meshPath) || !std::filesystem::exists(meshPath)) return false;

    const assets::GltfScene scene = assets::loadGltfScene(meshPath);
    if (scene.meshes.empty()) return false;

    std::vector<render::Vertex> vertices;
    std::vector<uint32_t> indices;
    const assets::GltfMesh* primary = nullptr;

    for (const assets::GltfMesh& part : scene.meshes) {
        if (part.vertices.empty()) continue;
        if (!primary) primary = &part;
        const uint32_t base = static_cast<uint32_t>(vertices.size());
        vertices.insert(vertices.end(), part.vertices.begin(), part.vertices.end());
        if (!part.indices.empty()) {
            for (uint32_t idx : part.indices) indices.push_back(base + idx);
        } else {
            for (uint32_t i = 0; i < part.vertices.size(); ++i) indices.push_back(base + i);
        }
    }

    if (vertices.size() < 24 || !primary) return false;

    result.primitive = createMeshFromCpu(device, vertices, indices);
    result.tint = primary->material.baseColor;
    result.metallic = primary->material.metallic;
    result.roughness = primary->material.roughness;

    result.albedo = loadGltfImage(device, scene, primary->material.albedoImage);
    result.normal = loadGltfImage(device, scene, primary->material.normalImage);
    result.metallicRoughness = loadGltfImage(device, scene, primary->material.metallicRoughnessImage);

    if (!result.albedo) {
        result.albedo = createSolidTexture(
            device,
            static_cast<uint8_t>(primary->material.baseColor.x * 255.0f),
            static_cast<uint8_t>(primary->material.baseColor.y * 255.0f),
            static_cast<uint8_t>(primary->material.baseColor.z * 255.0f));
    }
    if (!result.normal) result.normal = createSolidTexture(device, 128, 128, 255);
    if (!result.metallicRoughness) result.metallicRoughness = createSolidTexture(device, 0, 255, 0);
    core::Log::info("MeshCache: CC0/real glTF '{}' ({} verts)", meshPath, vertices.size());
    return true;
}

bool loadProceduralMesh(CachedMesh& result, rhi::IDevice& device, const std::string& meshPath) {
    if (meshPath.find("lunar_surface") != std::string::npos) {
        result.primitive = createPlane(device, 400.0f, 400.0f, 80);
        return true;
    }
    if (meshPath.find("lunar_lander") != std::string::npos) {
        result.primitive = createLanderProxy(device);
        if (!result.albedo) result.albedo = createSolidTexture(device, 180, 180, 190);
        result.metallic = 0.6f;
        result.roughness = 0.35f;
        return true;
    }
    if (meshPath.find("earth") != std::string::npos) {
        result.primitive = createSphere(device, 1.0f, 32, 24);
        if (!result.albedo) {
            result.albedo = assets::loadTexture2D(device, "assets/textures/earth_2k.jpg");
        }
        result.roughness = 0.6f;
        return true;
    }
    if (meshPath.find("fps_arm") != std::string::npos) {
        result.primitive = createFpsArmWeapon(device);
        if (!result.albedo) result.albedo = createSolidTexture(device, 155, 162, 172);
        result.metallic = 0.45f;
        result.roughness = 0.32f;
        return true;
    }
    if (meshPath.find("laser_rifle") != std::string::npos) {
        result.primitive = createLaserRifle(device);
        if (!result.albedo) result.albedo = createSolidTexture(device, 35, 40, 48);
        result.metallic = 0.7f;
        result.roughness = 0.25f;
        return true;
    }
    if (meshPath.find("laser_bolt") != std::string::npos) {
        result.primitive = createLaserBolt(device);
        if (!result.albedo) result.albedo = createSolidTexture(device, 80, 255, 255);
        return true;
    }
    if (meshPath.find("drone") != std::string::npos) {
        result.primitive = createHostileDrone(device);
        if (!result.albedo) result.albedo = createSolidTexture(device, 180, 55, 48);
        result.metallic = 0.65f;
        result.roughness = 0.28f;
        return true;
    }
    if (meshPath.find("rock_boulder") != std::string::npos) {
        result.primitive = createRockBoulder(device);
        if (!result.albedo) result.albedo = createSolidTexture(device, 95, 88, 82);
        result.metallic = 0.05f;
        result.roughness = 0.88f;
        return true;
    }
    if (meshPath.find("relay_tower") != std::string::npos) {
        result.primitive = createRelayTower(device);
        if (!result.albedo) result.albedo = createSolidTexture(device, 160, 165, 175);
        result.metallic = 0.7f;
        result.roughness = 0.38f;
        return true;
    }
    if (meshPath.find("comm_antenna") != std::string::npos) {
        result.primitive = createRelayTower(device);
        if (!result.albedo) result.albedo = createSolidTexture(device, 150, 158, 168);
        result.metallic = 0.72f;
        result.roughness = 0.35f;
        return true;
    }
    if (meshPath.find("combat_bunker") != std::string::npos) {
        result.primitive = createCube(device, 5.6f);
        if (!result.albedo) result.albedo = createSolidTexture(device, 108, 112, 118);
        result.metallic = 0.12f;
        result.roughness = 0.82f;
        return true;
    }
    if (meshPath.find("concrete_barrier") != std::string::npos) {
        result.primitive = createCube(device, 2.2f);
        if (!result.albedo) result.albedo = createSolidTexture(device, 138, 142, 148);
        result.metallic = 0.08f;
        result.roughness = 0.78f;
        return true;
    }
    if (meshPath.find("supply_crate") != std::string::npos) {
        result.primitive = createCube(device, 0.9f);
        if (!result.albedo) result.albedo = createSolidTexture(device, 120, 130, 95);
        result.metallic = 0.2f;
        result.roughness = 0.65f;
        return true;
    }
    if (meshPath.find("projectile") != std::string::npos) {
        result.primitive = createSphere(device, 0.12f, 8, 6);
        if (!result.albedo) result.albedo = createSolidTexture(device, 80, 255, 255);
        return true;
    }
    if (meshPath.find("stone_siege") != std::string::npos || meshPath.find("rock_pebble") != std::string::npos) {
        if (meshPath.find("pebble") != std::string::npos) {
            result.primitive = createSphere(device, 0.25f, 8, 6);
        } else if (meshPath.find("granite") != std::string::npos) {
            result.primitive = createRockBoulder(device);
        } else if (meshPath.find("explosive") != std::string::npos) {
            result.primitive = createSphere(device, 0.45f, 10, 8);
            if (!result.albedo) result.albedo = createSolidTexture(device, 140, 65, 40);
        } else if (meshPath.find("ground_plane") != std::string::npos) {
            result.primitive = createPlane(device, 40.0f, 40.0f, 4);
        } else if (meshPath.find("barrel") != std::string::npos) {
            result.primitive = createCube(device, 0.7f);
            if (!result.albedo) result.albedo = createSolidTexture(device, 150, 50, 40);
        } else if (meshPath.find("block_glass") != std::string::npos) {
            result.primitive = createCube(device, 1.0f);
            if (!result.albedo) result.albedo = createSolidTexture(device, 180, 220, 240);
        } else if (meshPath.find("block_wood") != std::string::npos) {
            result.primitive = createCube(device, 1.0f);
            if (!result.albedo) result.albedo = createSolidTexture(device, 140, 100, 65);
        } else if (meshPath.find("block") != std::string::npos) {
            result.primitive = createCube(device, 1.0f);
            if (!result.albedo) result.albedo = createSolidTexture(device, 125, 120, 115);
        } else if (meshPath.find("target_dummy") != std::string::npos) {
            result.primitive = createCube(device, 0.5f);
            if (!result.albedo) result.albedo = createSolidTexture(device, 220, 190, 165);
        } else {
            result.primitive = createRockBoulder(device);
        }
        result.metallic = 0.05f;
        result.roughness = 0.85f;
        return true;
    }
    return false;
}

} // namespace

MeshCache::MeshCache(rhi::IDevice& device) : m_device(device) {}

std::string MeshCache::cacheKey(const std::string& meshPath, const std::string& materialPath) const {
    return meshPath + "|" + materialPath;
}

const CachedMesh& MeshCache::get(const std::string& meshPath, const std::string& materialPath) {
    const std::string key = cacheKey(meshPath, materialPath);
    const auto it = m_cache.find(key);
    if (it != m_cache.end()) {
        return it->second;
    }
    const auto [inserted, _] = m_cache.emplace(key, loadOrFallback(meshPath, materialPath));
    return inserted->second;
}

void MeshCache::ensureDefaultTextures(CachedMesh& result) {
    if (!result.albedo) result.albedo = createSolidTexture(m_device, 200, 200, 200);
    if (!result.normal) result.normal = createSolidTexture(m_device, 128, 128, 255);
    if (!result.metallicRoughness) result.metallicRoughness = createSolidTexture(m_device, 0, 255, 0);
}

CachedMesh MeshCache::loadOrFallback(const std::string& meshPath, const std::string& materialPath) {
    CachedMesh result;

    const bool useDiskMaterial = !materialPath.empty() && std::filesystem::exists(materialPath)
                              && meshPath.find("/cc0/") == std::string::npos
                              && meshPath.find("\\cc0\\") == std::string::npos;

    if (useDiskMaterial) {
        applyDiskMaterial(m_device, result, assets::loadMaterialJson(materialPath));
    }

    if (tryLoadAssetMesh(result, m_device, meshPath)) {
        return result;
    }

    if (loadProceduralMesh(result, m_device, meshPath)) {
        ensureDefaultTextures(result);
        core::Log::info("MeshCache: procedural '{}'", meshPath);
        return result;
    }

    result.primitive = createCube(m_device, 1.0f);
    result.albedo = createCheckerTexture(m_device, 64);
    ensureDefaultTextures(result);
    core::Log::info("MeshCache: fallback cube '{}'", meshPath);
    return result;
}

} // namespace engine::render

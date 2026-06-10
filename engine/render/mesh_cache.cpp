#include "mesh_cache.hpp"

#include "engine/assets/gltf_loader.hpp"
#include "engine/assets/material_loader.hpp"
#include "engine/assets/texture_loader.hpp"
#include "engine/core/log.hpp"

#include <filesystem>

namespace engine::render {

namespace {

std::string resolveUri(const std::filesystem::path& base, const std::string& uri) {
    if (uri.empty()) return {};
    std::filesystem::path path(uri);
    if (!path.is_absolute() && path.string().rfind("assets/", 0) == 0) {
        return path.lexically_normal().string();
    }
    return (base / uri).lexically_normal().string();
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

    if (!materialPath.empty() && std::filesystem::exists(materialPath)) {
        applyDiskMaterial(m_device, result, assets::loadMaterialJson(materialPath));
    }

    if (std::filesystem::exists(meshPath)) {
        const assets::GltfScene scene = assets::loadGltfScene(meshPath);
        if (!scene.meshes.empty() && !scene.meshes.front().vertices.empty()) {
            const assets::GltfMesh& mesh = scene.meshes.front();
            const auto base = std::filesystem::path(meshPath).parent_path();

            std::vector<uint32_t> indices = mesh.indices;
            if (indices.empty()) {
                indices.resize(mesh.vertices.size());
                for (uint32_t i = 0; i < indices.size(); ++i) indices[i] = i;
            }
            result.primitive = createMeshFromCpu(m_device, mesh.vertices, indices);
            result.tint = mesh.material.baseColor;
            result.metallic = mesh.material.metallic;
            result.roughness = mesh.material.roughness;

            if (!result.albedo) {
                const std::string albedoPath = resolveUri(base, mesh.material.albedoTexture);
                if (!albedoPath.empty()) result.albedo = assets::loadTexture2D(m_device, albedoPath);
            }
            {
                const std::string normalPath = resolveUri(base, mesh.material.normalTexture);
                if (!normalPath.empty()) result.normal = assets::loadTexture2D(m_device, normalPath);
            }
            {
                const std::string mrPath = resolveUri(base, mesh.material.metallicRoughnessTexture);
                if (!mrPath.empty()) result.metallicRoughness = assets::loadTexture2D(m_device, mrPath);
            }
            if (!result.albedo) {
                result.albedo = createSolidTexture(
                    m_device,
                    static_cast<uint8_t>(mesh.material.baseColor.x * 255.0f),
                    static_cast<uint8_t>(mesh.material.baseColor.y * 255.0f),
                    static_cast<uint8_t>(mesh.material.baseColor.z * 255.0f));
            }
            ensureDefaultTextures(result);
            core::Log::info("MeshCache: glTF PBR '{}'", meshPath);
            return result;
        }
    }

    if (meshPath.find("lunar_surface") != std::string::npos) {
        result.primitive = createPlane(m_device, 400.0f, 400.0f, 48);
    } else if (meshPath.find("lunar_lander") != std::string::npos) {
        result.primitive = createLanderProxy(m_device);
        result.albedo = createSolidTexture(m_device, 180, 180, 190);
        result.metallic = 0.6f;
        result.roughness = 0.35f;
    } else if (meshPath.find("earth") != std::string::npos) {
        result.primitive = createSphere(m_device, 1.0f, 24, 16);
        result.albedo = assets::loadTexture2D(m_device, "assets/textures/earth_2k.jpg");
        result.roughness = 0.6f;
    } else if (meshPath.find("fps_arm") != std::string::npos) {
        result.primitive = createFpsArmWeapon(m_device);
        result.albedo = createSolidTexture(m_device, 140, 148, 158);
        result.metallic = 0.35f;
        result.roughness = 0.45f;
    } else if (meshPath.find("laser_rifle") != std::string::npos) {
        result.primitive = createLaserRifle(m_device);
        result.albedo = createSolidTexture(m_device, 35, 40, 48);
        result.metallic = 0.7f;
        result.roughness = 0.25f;
    } else if (meshPath.find("laser_bolt") != std::string::npos) {
        result.primitive = createLaserBolt(m_device);
        result.albedo = createSolidTexture(m_device, 80, 255, 255);
        result.metallic = 0.0f;
        result.roughness = 0.0f;
    } else if (meshPath.find("drone") != std::string::npos) {
        result.primitive = createHostileDrone(m_device);
        result.albedo = createSolidTexture(m_device, 140, 45, 42);
        result.metallic = 0.65f;
        result.roughness = 0.32f;
    } else if (meshPath.find("rock_boulder") != std::string::npos) {
        result.primitive = createRockBoulder(m_device);
        result.albedo = createSolidTexture(m_device, 95, 88, 82);
        result.metallic = 0.05f;
        result.roughness = 0.88f;
    } else if (meshPath.find("relay_tower") != std::string::npos) {
        result.primitive = createRelayTower(m_device);
        result.albedo = createSolidTexture(m_device, 160, 165, 175);
        result.metallic = 0.7f;
        result.roughness = 0.38f;
    } else if (meshPath.find("supply_crate") != std::string::npos) {
        result.primitive = createCube(m_device, 0.9f);
        result.albedo = createSolidTexture(m_device, 120, 130, 95);
        result.metallic = 0.2f;
        result.roughness = 0.65f;
    } else if (meshPath.find("projectile") != std::string::npos) {
        result.primitive = createSphere(m_device, 0.12f, 8, 6);
        result.albedo = createSolidTexture(m_device, 80, 255, 255);
    } else {
        result.primitive = createCube(m_device, 1.0f);
        result.albedo = createCheckerTexture(m_device, 64);
    }

    ensureDefaultTextures(result);
    core::Log::info("MeshCache: fallback '{}'", meshPath);
    return result;
}

} // namespace engine::render

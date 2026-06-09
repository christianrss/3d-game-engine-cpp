#pragma once

#include "primitives.hpp"
#include "rhi/device.hpp"
#include "rhi/texture.hpp"

#include "engine/math/types.hpp"

#include <string>
#include <unordered_map>

namespace engine::render {

struct CachedMesh {
    MeshPrimitive primitive;
    rhi::TexturePtr albedo;
    rhi::TexturePtr normal;
    rhi::TexturePtr metallicRoughness;
    float metallic = 0.0f;
    float roughness = 1.0f;
    math::Vec4 tint{1.0f};
};

class MeshCache {
public:
    explicit MeshCache(rhi::IDevice& device);

    [[nodiscard]] const CachedMesh& get(const std::string& meshPath,
                                        const std::string& materialPath = {});

private:
    CachedMesh loadOrFallback(const std::string& meshPath, const std::string& materialPath);
    std::string cacheKey(const std::string& meshPath, const std::string& materialPath) const;
    void ensureDefaultTextures(CachedMesh& result);

    rhi::IDevice& m_device;
    std::unordered_map<std::string, CachedMesh> m_cache;
};

} // namespace engine::render

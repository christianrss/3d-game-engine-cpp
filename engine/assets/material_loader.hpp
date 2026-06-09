#pragma once

#include "engine/math/types.hpp"

#include <string>

namespace engine::assets {

struct DiskMaterial {
    std::string albedo;
    std::string normal;
    std::string metallicRoughness;
    float metallic = 0.0f;
    float roughness = 1.0f;
};

[[nodiscard]] DiskMaterial loadMaterialJson(const std::string& path);

} // namespace engine::assets

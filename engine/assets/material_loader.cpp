#include "material_loader.hpp"

#include "engine/core/log.hpp"

#include <fstream>
#include <nlohmann/json.hpp>

namespace engine::assets {

DiskMaterial loadMaterialJson(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        core::Log::warn("Material JSON não encontrado: {}", path);
        return {};
    }

    const auto json = nlohmann::json::parse(file);
    DiskMaterial mat;
    mat.albedo = json.value("albedo", "");
    mat.normal = json.value("normal", "");
    mat.metallicRoughness = json.value("metallicRoughness", "");
    mat.metallic = json.value("metallic", 0.0f);
    mat.roughness = json.value("roughness", 1.0f);
    core::Log::info("Material carregado: {}", path);
    return mat;
}

} // namespace engine::assets

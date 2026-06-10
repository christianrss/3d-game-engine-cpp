#pragma once

/// @brief Carregador glTF 2.0 PBR (tinygltf).
/// Suporta meshes metallic-roughness, normais e tangentes.

#include "engine/math/types.hpp"
#include "engine/render/primitives.hpp"

#include <string>
#include <vector>

namespace engine::assets {

struct GltfImage {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> rgba;
    std::string filePath;
};

struct PbrMaterial {
    math::Vec4 baseColor{1.0f};
    float metallic = 0.0f;
    float roughness = 1.0f;
    int albedoImage = -1;
    int normalImage = -1;
    int metallicRoughnessImage = -1;
};

struct GltfMesh {
    std::vector<render::Vertex> vertices;
    std::vector<uint32_t> indices;
    PbrMaterial material;
    std::string name;
};

struct GltfScene {
    std::vector<GltfMesh> meshes;
    std::vector<GltfImage> images;
};

/// Carrega cena glTF do disco. Retorna cena vazia se falhar (log de erro).
[[nodiscard]] GltfScene loadGltfScene(const std::string& path);

} // namespace engine::assets

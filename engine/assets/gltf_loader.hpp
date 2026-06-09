#pragma once

/// @brief Carregador glTF 2.0 PBR (tinygltf).
/// Suporta meshes metallic-roughness, normais e tangentes.

#include "engine/math/types.hpp"
#include "engine/render/primitives.hpp"

#include <string>
#include <vector>

namespace engine::assets {

struct PbrMaterial {
    math::Vec4 baseColor{1.0f};
    float metallic = 0.0f;
    float roughness = 1.0f;
    std::string albedoTexture;
    std::string normalTexture;
    std::string metallicRoughnessTexture;
};

struct GltfMesh {
    std::vector<render::Vertex> vertices;
    std::vector<uint32_t> indices;
    PbrMaterial material;
    std::string name;
};

struct GltfScene {
    std::vector<GltfMesh> meshes;
    std::vector<std::string> textures;
};

/// Carrega cena glTF do disco. Retorna cena vazia se falhar (log de erro).
[[nodiscard]] GltfScene loadGltfScene(const std::string& path);

} // namespace engine::assets

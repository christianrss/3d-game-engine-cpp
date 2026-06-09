#include "gltf_loader.hpp"

#include "engine/core/log.hpp"

#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <tiny_gltf.h>

namespace engine::assets {

namespace {

math::Vec3 readVec3(const std::vector<double>& v) {
    if (v.size() < 3) return {};
    return {static_cast<float>(v[0]), static_cast<float>(v[1]), static_cast<float>(v[2])};
}

void readAccessorVertices(const tinygltf::Model& model, int accessorIndex, std::vector<render::Vertex>& out) {
    if (accessorIndex < 0) return;
    const auto& accessor = model.accessors[accessorIndex];
    const auto& bufferView = model.bufferViews[accessor.bufferView];
    const auto& buffer = model.buffers[bufferView.buffer];
    const float* data = reinterpret_cast<const float*>(&buffer.data[bufferView.byteOffset + accessor.byteOffset]);
    const std::size_t count = accessor.count;
    if (out.size() < count) out.resize(count);
    for (std::size_t i = 0; i < count; ++i) {
        out[i].position = {data[i * 3 + 0], data[i * 3 + 1], data[i * 3 + 2]};
    }
}

} // namespace

GltfScene loadGltfScene(const std::string& path) {
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err;
    std::string warn;

    const bool ok = loader.LoadASCIIFromFile(&model, &err, &warn, path)
                 || loader.LoadBinaryFromFile(&model, &err, &warn, path);

    if (!warn.empty()) core::Log::warn("glTF: {}", warn);
    if (!ok) {
        core::Log::error("glTF falhou '{}': {}", path, err);
        return {};
    }

    GltfScene scene;
    for (const auto& image : model.images) {
        scene.textures.push_back(image.uri);
    }

    for (const auto& gltfMesh : model.meshes) {
        for (const auto& primitive : gltfMesh.primitives) {
            GltfMesh mesh;
            mesh.name = gltfMesh.name;

            std::vector<render::Vertex> vertices;
            if (auto it = primitive.attributes.find("POSITION"); it != primitive.attributes.end()) {
                readAccessorVertices(model, it->second, vertices);
            }
            if (auto it = primitive.attributes.find("NORMAL"); it != primitive.attributes.end()) {
                const auto& accessor = model.accessors[it->second];
                const auto& bufferView = model.bufferViews[accessor.bufferView];
                const auto& buffer = model.buffers[bufferView.buffer];
                const float* data = reinterpret_cast<const float*>(&buffer.data[bufferView.byteOffset + accessor.byteOffset]);
                for (std::size_t i = 0; i < accessor.count && i < vertices.size(); ++i) {
                    vertices[i].normal = {data[i * 3], data[i * 3 + 1], data[i * 3 + 2]};
                }
            }
            if (auto it = primitive.attributes.find("TEXCOORD_0"); it != primitive.attributes.end()) {
                const auto& accessor = model.accessors[it->second];
                const auto& bufferView = model.bufferViews[accessor.bufferView];
                const auto& buffer = model.buffers[bufferView.buffer];
                const float* data = reinterpret_cast<const float*>(&buffer.data[bufferView.byteOffset + accessor.byteOffset]);
                for (std::size_t i = 0; i < accessor.count && i < vertices.size(); ++i) {
                    vertices[i].texCoord = {data[i * 2], data[i * 2 + 1]};
                }
            }

            if (primitive.indices >= 0) {
                const auto& accessor = model.accessors[primitive.indices];
                const auto& bufferView = model.bufferViews[accessor.bufferView];
                const auto& buffer = model.buffers[bufferView.buffer];
                const uint8_t* base = &buffer.data[bufferView.byteOffset + accessor.byteOffset];
                for (std::size_t i = 0; i < accessor.count; ++i) {
                    uint32_t index = 0;
                    if (accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) {
                        index = reinterpret_cast<const uint16_t*>(base)[i];
                    } else if (accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT) {
                        index = reinterpret_cast<const uint32_t*>(base)[i];
                    }
                    mesh.indices.push_back(index);
                }
            }

            if (primitive.material >= 0) {
                const auto& mat = model.materials[primitive.material];
                if (mat.pbrMetallicRoughness.baseColorFactor.size() >= 4) {
                    const auto& c = mat.pbrMetallicRoughness.baseColorFactor;
                    mesh.material.baseColor = {static_cast<float>(c[0]), static_cast<float>(c[1]),
                                               static_cast<float>(c[2]), static_cast<float>(c[3])};
                }
                mesh.material.metallic = static_cast<float>(mat.pbrMetallicRoughness.metallicFactor);
                mesh.material.roughness = static_cast<float>(mat.pbrMetallicRoughness.roughnessFactor);
                if (mat.pbrMetallicRoughness.baseColorTexture.index >= 0) {
                    const auto& tex = model.textures[mat.pbrMetallicRoughness.baseColorTexture.index];
                    if (tex.source >= 0) mesh.material.albedoTexture = model.images[tex.source].uri;
                }
            }

            mesh.vertices = std::move(vertices);
            scene.meshes.push_back(std::move(mesh));
        }
    }

    core::Log::info("glTF carregado: {} meshes de '{}'", scene.meshes.size(), path);
    return scene;
}

} // namespace engine::assets

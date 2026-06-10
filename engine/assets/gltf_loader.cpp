#include "gltf_loader.hpp"

#include "engine/core/log.hpp"

#include <filesystem>

#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <tiny_gltf.h>

namespace engine::assets {

namespace {

std::size_t componentCount(int type) {
    switch (type) {
    case TINYGLTF_TYPE_VEC2: return 2;
    case TINYGLTF_TYPE_VEC3: return 3;
    case TINYGLTF_TYPE_VEC4: return 4;
    default: return 1;
    }
}

std::size_t componentTypeSize(int componentType) {
    switch (componentType) {
    case TINYGLTF_COMPONENT_TYPE_BYTE: return 1;
    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE: return 1;
    case TINYGLTF_COMPONENT_TYPE_SHORT: return 2;
    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT: return 2;
    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT: return 4;
    case TINYGLTF_COMPONENT_TYPE_FLOAT: return 4;
    default: return 4;
    }
}

using Vec3Member = math::Vec3 render::Vertex::*;

void readVec3Attribute(const tinygltf::Model& model, int accessorIndex, std::vector<render::Vertex>& out,
                       Vec3Member field) {
    if (accessorIndex < 0) return;
    const auto& accessor = model.accessors[accessorIndex];
    const auto& bufferView = model.bufferViews[accessor.bufferView];
    const auto& buffer = model.buffers[bufferView.buffer];

    const std::size_t comps = componentCount(accessor.type);
    const std::size_t compSize = componentTypeSize(accessor.componentType);
    const std::size_t elementBytes = comps * compSize;
    const std::size_t stride = bufferView.byteStride > 0 ? bufferView.byteStride : elementBytes;

    const uint8_t* base = &buffer.data[bufferView.byteOffset + accessor.byteOffset];
    if (out.size() < accessor.count) out.resize(accessor.count);

    for (std::size_t i = 0; i < accessor.count; ++i) {
        const float* v = reinterpret_cast<const float*>(base + i * stride);
        (out[i].*field) = {v[0], v[1], v[2]};
    }
}

void readVec2Attribute(const tinygltf::Model& model, int accessorIndex, std::vector<render::Vertex>& out) {
    if (accessorIndex < 0) return;
    const auto& accessor = model.accessors[accessorIndex];
    const auto& bufferView = model.bufferViews[accessor.bufferView];
    const auto& buffer = model.buffers[bufferView.buffer];

    const std::size_t comps = componentCount(accessor.type);
    const std::size_t compSize = componentTypeSize(accessor.componentType);
    const std::size_t elementBytes = comps * compSize;
    const std::size_t stride = bufferView.byteStride > 0 ? bufferView.byteStride : elementBytes;

    const uint8_t* base = &buffer.data[bufferView.byteOffset + accessor.byteOffset];
    if (out.size() < accessor.count) out.resize(accessor.count);

    for (std::size_t i = 0; i < accessor.count; ++i) {
        const float* v = reinterpret_cast<const float*>(base + i * stride);
        out[i].texCoord = {v[0], v[1]};
    }
}

GltfImage decodeImage(const tinygltf::Image& image, const std::filesystem::path& baseDir) {
    GltfImage out;
    if (!image.uri.empty()) {
        if (image.uri.rfind("data:", 0) == 0) {
            if (image.width <= 0 || image.height <= 0 || image.image.empty()) return out;
            out.width = image.width;
            out.height = image.height;
            out.rgba = image.image;
            if (image.component == 3) {
                out.rgba.reserve(static_cast<std::size_t>(out.width * out.height * 4));
                for (std::size_t i = 0; i < image.image.size(); i += 3) {
                    out.rgba.push_back(image.image[i + 0]);
                    out.rgba.push_back(image.image[i + 1]);
                    out.rgba.push_back(image.image[i + 2]);
                    out.rgba.push_back(255);
                }
            }
            return out;
        }
        std::filesystem::path path(image.uri);
        out.filePath = path.is_absolute() ? path.lexically_normal().string()
                                          : (baseDir / path).lexically_normal().string();
        return out;
    }
    if (image.width <= 0 || image.height <= 0 || image.image.empty()) return out;

    out.width = image.width;
    out.height = image.height;
    out.rgba = image.image;
    if (image.component == 3) {
        std::vector<uint8_t> rgba;
        rgba.reserve(static_cast<std::size_t>(out.width * out.height * 4));
        for (std::size_t i = 0; i < image.image.size(); i += 3) {
            rgba.push_back(image.image[i + 0]);
            rgba.push_back(image.image[i + 1]);
            rgba.push_back(image.image[i + 2]);
            rgba.push_back(255);
        }
        out.rgba = std::move(rgba);
    }
    return out;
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

    const std::filesystem::path filePath(path);
    const std::filesystem::path baseDir = filePath.parent_path();

    GltfScene scene;
    scene.images.reserve(model.images.size());
    for (const auto& image : model.images) {
        scene.images.push_back(decodeImage(image, baseDir));
    }

    for (const auto& gltfMesh : model.meshes) {
        for (const auto& primitive : gltfMesh.primitives) {
            GltfMesh mesh;
            mesh.name = gltfMesh.name;

            std::vector<render::Vertex> vertices;
            if (auto it = primitive.attributes.find("POSITION"); it != primitive.attributes.end()) {
                readVec3Attribute(model, it->second, vertices, &render::Vertex::position);
            }
            if (auto it = primitive.attributes.find("NORMAL"); it != primitive.attributes.end()) {
                readVec3Attribute(model, it->second, vertices, &render::Vertex::normal);
            }
            if (auto it = primitive.attributes.find("TEXCOORD_0"); it != primitive.attributes.end()) {
                readVec2Attribute(model, it->second, vertices);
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
                    mesh.material.albedoImage = tex.source;
                }
                if (mat.normalTexture.index >= 0) {
                    const auto& tex = model.textures[mat.normalTexture.index];
                    mesh.material.normalImage = tex.source;
                }
                if (mat.pbrMetallicRoughness.metallicRoughnessTexture.index >= 0) {
                    const auto& tex = model.textures[mat.pbrMetallicRoughness.metallicRoughnessTexture.index];
                    mesh.material.metallicRoughnessImage = tex.source;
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

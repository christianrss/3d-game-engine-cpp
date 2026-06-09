#include "texture_loader.hpp"

#include "engine/core/log.hpp"
#include "engine/math/types.hpp"

#include <stb_image.h>

#include <filesystem>

namespace engine::assets {

namespace {

render::rhi::TexturePtr uploadRgba(render::rhi::IDevice& device, int w, int h, const uint8_t* pixels) {
    return device.createTexture({
        .width = static_cast<uint32_t>(w),
        .height = static_cast<uint32_t>(h),
        .format = render::rhi::Format::R8G8B8A8_UNORM,
        .usage = render::rhi::TextureUsage::Sampled,
        .initialData = pixels,
    });
}

} // namespace

render::rhi::TexturePtr loadTexture2D(render::rhi::IDevice& device, const std::string& path) {
    if (!std::filesystem::exists(path)) {
        core::Log::warn("Textura não encontrada: {}", path);
        return {};
    }

    int w = 0;
    int h = 0;
    int comp = 0;
    stbi_uc* pixels = stbi_load(path.c_str(), &w, &h, &comp, STBI_rgb_alpha);
    if (!pixels) {
        core::Log::error("stb falhou ao carregar '{}'", path);
        return {};
    }

    auto texture = uploadRgba(device, w, h, pixels);
    stbi_image_free(pixels);
    core::Log::info("Textura carregada: {} ({}x{})", path, w, h);
    return texture;
}

math::Vec3 loadHdrAmbientColor(const std::string& path) {
    if (!std::filesystem::exists(path)) {
        return {0.03f, 0.035f, 0.05f};
    }

    int w = 0;
    int h = 0;
    int comp = 0;
    float* pixels = stbi_loadf(path.c_str(), &w, &h, &comp, 3);
    if (!pixels) {
        core::Log::warn("HDR não carregado para IBL: {}", path);
        return {0.03f, 0.035f, 0.05f};
    }

    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    const std::size_t count = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    for (std::size_t i = 0; i < count; ++i) {
        r += pixels[i * 3 + 0];
        g += pixels[i * 3 + 1];
        b += pixels[i * 3 + 2];
    }
    stbi_image_free(pixels);

    const float inv = 1.0f / static_cast<float>(count);
    math::Vec3 ambient{
        static_cast<float>(r * inv * 0.25),
        static_cast<float>(g * inv * 0.25),
        static_cast<float>(b * inv * 0.25),
    };
    core::Log::info("IBL ambiente de '{}': ({:.3f}, {:.3f}, {:.3f})", path, ambient.x, ambient.y, ambient.z);
    return ambient;
}

} // namespace engine::assets

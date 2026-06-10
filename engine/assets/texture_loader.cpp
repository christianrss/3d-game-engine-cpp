#include "texture_loader.hpp"

#include "engine/core/log.hpp"
#include "engine/math/types.hpp"

#include <stb_image.h>

#include <algorithm>
#include <filesystem>
#include <vector>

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

render::rhi::TexturePtr uploadTextureRgba(render::rhi::IDevice& device, int width, int height,
                                            const uint8_t* pixels) {
    if (width <= 0 || height <= 0 || !pixels) return {};
    auto texture = uploadRgba(device, width, height, pixels);
    if (texture) {
        core::Log::info("Textura embutida carregada ({}x{})", width, height);
    }
    return texture;
}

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

render::rhi::TexturePtr loadHdrEquirect(render::rhi::IDevice& device, const std::string& path) {
    if (!std::filesystem::exists(path)) {
        return {};
    }

    int w = 0;
    int h = 0;
    int comp = 0;
    float* pixels = stbi_loadf(path.c_str(), &w, &h, &comp, 3);
    if (!pixels) {
        return {};
    }

    const int outW = std::min(w, 2048);
    const int outH = std::max(1, outW / 2);
    std::vector<uint8_t> rgba(static_cast<std::size_t>(outW) * static_cast<std::size_t>(outH) * 4);

    for (int y = 0; y < outH; ++y) {
        for (int x = 0; x < outW; ++x) {
            const int sx = x * w / outW;
            const int sy = y * h / outH;
            const float* src = &pixels[(sy * w + sx) * 3];
            constexpr float exposure = 2.8f;
            const math::Vec3 hdr{src[0] * exposure, src[1] * exposure, src[2] * exposure};
            const std::size_t i = static_cast<std::size_t>(y * outW + x) * 4;
            rgba[i + 0] = static_cast<uint8_t>(std::min(hdr.x, 1.0f) * 255.0f);
            rgba[i + 1] = static_cast<uint8_t>(std::min(hdr.y, 1.0f) * 255.0f);
            rgba[i + 2] = static_cast<uint8_t>(std::min(hdr.z, 1.0f) * 255.0f);
            rgba[i + 3] = 255;
        }
    }
    stbi_image_free(pixels);

    auto tex = uploadRgba(device, outW, outH, rgba.data());
    core::Log::info("HDR equirect sky: {} ({}x{})", path, outW, outH);
    return tex;
}

} // namespace engine::assets

#include "terrain_height.hpp"

#include <cmath>

namespace engine::math {

float sampleTerrainHeight(float x, float z) {
    float h = std::sin(x * 0.12f) * std::cos(z * 0.10f) * 1.2f;
    h += std::sin(x * 0.31f + 1.1f) * std::cos(z * 0.27f + 0.4f) * 0.55f;
    h += std::sin(x * 0.07f) * std::sin(z * 0.09f) * 0.35f;
    h += std::sin(x * 0.55f + z * 0.41f) * 0.18f;
    return h;
}

} // namespace engine::math

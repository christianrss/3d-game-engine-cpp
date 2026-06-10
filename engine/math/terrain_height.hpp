#pragma once

namespace engine::math {

/// Altura do terreno lunar (sincronizado com generate_plane / createPlane).
[[nodiscard]] float sampleTerrainHeight(float x, float z);

} // namespace engine::math

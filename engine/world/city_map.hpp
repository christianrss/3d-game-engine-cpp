#pragma once

#include "engine/math/types.hpp"

#include <string>
#include <vector>

namespace engine::world {

struct RoadSegment {
    std::string id;
    std::vector<math::Vec3> points;
    int lanes = 1;
};

struct SidewalkPath {
    std::string id;
    std::vector<math::Vec3> points;
};

struct PlacedProp {
    std::string mesh;
    math::Vec3 position{0.0f};
    math::Vec3 scale{1.0f};
    float rotationY = 0.0f;
};

struct CityLayout {
    float sizeM = 1000.0f;
    std::vector<RoadSegment> roads;
    std::vector<SidewalkPath> sidewalks;
    std::vector<PlacedProp> buildings;
    std::vector<PlacedProp> roadTiles;
};

[[nodiscard]] CityLayout loadCityLayout(const std::string& path);

} // namespace engine::world

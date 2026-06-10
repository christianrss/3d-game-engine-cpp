#include "city_map.hpp"

#include "engine/core/log.hpp"

#include <fstream>
#include <nlohmann/json.hpp>

namespace engine::world {

namespace {

math::Vec3 readVec3(const nlohmann::json& arr) {
    return {arr.at(0).get<float>(), arr.at(1).get<float>(), arr.at(2).get<float>()};
}

std::vector<math::Vec3> readPoints(const nlohmann::json& arr) {
    std::vector<math::Vec3> out;
    out.reserve(arr.size());
    for (const auto& p : arr) out.push_back(readVec3(p));
    return out;
}

} // namespace

CityLayout loadCityLayout(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        core::Log::error("City layout não encontrado: {}", path);
        return {};
    }

    const nlohmann::json root = nlohmann::json::parse(in);
    CityLayout layout;
    layout.sizeM = root.value("size_m", 1000.0f);

    for (const auto& road : root.at("roads")) {
        layout.roads.push_back({
            .id = road.value("id", ""),
            .points = readPoints(road.at("points")),
            .lanes = road.value("lanes", 1),
        });
    }
    for (const auto& sw : root.at("sidewalks")) {
        layout.sidewalks.push_back({
            .id = sw.value("id", ""),
            .points = readPoints(sw.at("points")),
        });
    }
    auto readProps = [](const nlohmann::json& arr) {
        std::vector<PlacedProp> props;
        for (const auto& item : arr) {
            const auto pos = readVec3(item.at("pos"));
            math::Vec3 scale{1.0f};
            if (item.contains("scale")) {
                if (item.at("scale").is_array()) {
                    scale = readVec3(item.at("scale"));
                } else {
                    const float s = item.at("scale").get<float>();
                    scale = {s, s, s};
                }
            }
            props.push_back({
                .mesh = item.at("mesh").get<std::string>(),
                .position = pos,
                .scale = scale,
                .rotationY = item.value("rot_y", 0.0f) * 3.14159265f / 180.0f,
            });
        }
        return props;
    };

    if (root.contains("building_slots")) layout.buildings = readProps(root.at("building_slots"));
    if (root.contains("road_tiles")) layout.roadTiles = readProps(root.at("road_tiles"));

    core::Log::info("City layout: {} ruas, {} prédios, {} tiles",
                    layout.roads.size(), layout.buildings.size(), layout.roadTiles.size());
    return layout;
}

} // namespace engine::world

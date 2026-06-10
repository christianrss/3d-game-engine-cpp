#include "save_system.hpp"

#include "engine/core/log.hpp"

#include <fstream>
#include <nlohmann/json.hpp>

namespace engine::save {

bool saveToFile(const SaveSnapshot& snapshot, const std::string& path) {
    nlohmann::json root{
        {"time_of_day", snapshot.timeOfDayHours},
        {"player", {snapshot.playerPosition.x, snapshot.playerPosition.y, snapshot.playerPosition.z}},
        {"in_vehicle", snapshot.inVehicle},
    };
    std::ofstream out(path);
    if (!out) return false;
    out << root.dump(2);
    core::Log::info("Save gravado: {}", path);
    return true;
}

bool loadFromFile(SaveSnapshot& snapshot, const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    const nlohmann::json root = nlohmann::json::parse(in);
    snapshot.timeOfDayHours = root.value("time_of_day", 8.0f);
    snapshot.inVehicle = root.value("in_vehicle", false);
    if (root.contains("player")) {
        snapshot.playerPosition = {root["player"][0], root["player"][1], root["player"][2]};
    }
    core::Log::info("Save carregado: {}", path);
    return true;
}

} // namespace engine::save

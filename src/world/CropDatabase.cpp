#include "world/CropDatabase.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

using json = nlohmann::json;

bool CropDatabase::load(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        spdlog::error("CropDatabase: cannot open '{}'", path);
        return false;
    }

    json root = json::parse(file, nullptr, false);
    if (root.is_discarded()) {
        spdlog::error("CropDatabase: JSON parse error in '{}'", path);
        return false;
    }

    if (!root.contains("crops") || !root["crops"].is_array()) {
        spdlog::error("CropDatabase: missing 'crops' array in '{}'", path);
        return false;
    }

    for (const auto& entry : root["crops"]) {
        CropDefinition def;
        def.id            = entry.value("id", "");
        def.name          = entry.value("name", "");
        def.growthDays    = entry.value("growthDays", 4);
        def.baseValue     = entry.value("baseValue", 40);
        def.seedCost      = entry.value("seedCost", 10);
        def.waterRequired = entry.value("waterRequired", true);

        if (entry.contains("seasons") && entry["seasons"].is_array()) {
            for (const auto& s : entry["seasons"]) {
                def.seasons.push_back(s.get<std::string>());
            }
        }

        if (def.id.empty()) {
            spdlog::warn("CropDatabase: skipping entry with empty id");
            continue;
        }

        spdlog::info("CropDatabase: loaded '{}' ({} days, {} credits)",
                     def.id, def.growthDays, def.baseValue);
        m_crops[def.id] = std::move(def);
    }

    spdlog::info("CropDatabase: {} crop(s) loaded", m_crops.size());
    return !m_crops.empty();
}

const CropDefinition* CropDatabase::find(const std::string& id) const {
    auto it = m_crops.find(id);
    return (it != m_crops.end()) ? &it->second : nullptr;
}

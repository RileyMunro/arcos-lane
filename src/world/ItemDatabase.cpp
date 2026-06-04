#include "world/ItemDatabase.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

using json = nlohmann::json;

static ItemCategory parseCategory(const std::string& str) {
    if (str == "crop")    return ItemCategory::Crop;
    if (str == "seed")    return ItemCategory::Seed;
    if (str == "tool")    return ItemCategory::Tool;
    if (str == "crafted") return ItemCategory::Crafted;
    return ItemCategory::Misc;
}

bool ItemDatabase::load(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        spdlog::error("ItemDatabase: cannot open '{}'", path);
        return false;
    }

    json root = json::parse(file, nullptr, false);
    if (root.is_discarded()) {
        spdlog::error("ItemDatabase: JSON parse error in '{}'", path);
        return false;
    }

    if (!root.contains("items") || !root["items"].is_array()) {
        spdlog::error("ItemDatabase: missing 'items' array in '{}'", path);
        return false;
    }

    for (const auto& entry : root["items"]) {
        ItemDefinition def;
        def.id          = entry.value("id", "");
        def.name        = entry.value("name", "");
        def.category    = parseCategory(entry.value("category", "misc"));
        def.stackSize   = entry.value("stackSize", 99);
        def.baseValue   = entry.value("baseValue", 0);
        def.spriteSheet = entry.value("spriteSheet", "");
        def.plantsCropId  = entry.value("plantsCropId", "");
        def.toolType      = entry.value("toolType", "");
        def.maxDurability = entry.value("maxDurability", -1);

        if (entry.contains("spriteRect") && entry["spriteRect"].is_object()) {
            const auto& sr = entry["spriteRect"];
            def.spriteRect.x = sr.value("x", 0);
            def.spriteRect.y = sr.value("y", 0);
            def.spriteRect.w = sr.value("w", 16);
            def.spriteRect.h = sr.value("h", 16);
        }

        if (def.id.empty()) {
            spdlog::warn("ItemDatabase: skipping entry with empty id");
            continue;
        }

        spdlog::info("ItemDatabase: loaded '{}' ({})", def.id, def.name);
        m_items[def.id] = std::move(def);
    }

    spdlog::info("ItemDatabase: {} item(s) loaded", m_items.size());
    return !m_items.empty();
}

const ItemDefinition* ItemDatabase::find(const std::string& id) const {
    auto it = m_items.find(id);
    return (it != m_items.end()) ? &it->second : nullptr;
}

#pragma once

#include <string>
#include <unordered_map>
#include <vector>

// Static definition of a crop type, loaded from data/crops.json.
// Immutable after load. Shared across all farm tiles via const reference.
struct CropDefinition {
    std::string              id;            // "glowwheat"
    std::string              name;          // "Glowwheat"
    std::vector<std::string> seasons;       // ["spring", "summer"]
    int  growthDays    = 4;                 // total stages (1 stage per watered day)
    int  baseValue     = 40;                // sell price at quality 0 (credits)
    int  seedCost      = 10;                // buy price for seeds
    bool waterRequired = true;              // must water daily (all Phase 2 crops)
};

// Loads and provides read-only access to crop definitions.
// One global instance, initialized at startup before FarmingSystem.
class CropDatabase {
public:
    // Load from JSON file. Returns false on parse error. Logs via spdlog.
    bool load(const std::string& path);

    // Lookup by crop ID. Returns nullptr if not found.
    const CropDefinition* find(const std::string& id) const;

    // All loaded definitions (for seed selection, shop UI, etc.)
    const std::unordered_map<std::string, CropDefinition>& all() const { return m_crops; }

private:
    std::unordered_map<std::string, CropDefinition> m_crops;
};

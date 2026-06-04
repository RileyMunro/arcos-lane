#pragma once

#include <SDL.h>
#include <string>
#include <unordered_map>

// Categories for item behavior dispatch.
enum class ItemCategory {
    Crop,       // harvested produce (glowwheat, moonpods, nocturnips)
    Seed,       // plantable seeds (glowwheat_seed, etc.)
    Tool,       // cultivator, hydropulse, harvester_gauntlet
    Crafted,    // processed goods (glowbrew)
    Misc        // future catch-all
};

// Static definition of an item type, loaded from data/items.json.
// Immutable after load. Shared across all inventory slots via const pointer.
struct ItemDefinition {
    std::string  id;                          // "glowwheat_seed"
    std::string  name;                        // "Glowwheat Seeds"
    ItemCategory category = ItemCategory::Misc;
    int          stackSize = 99;
    int          baseValue = 0;               // sell price in credits (0 = unsellable)

    // Sprite info: which sheet + rect within it.
    std::string  spriteSheet;                 // "assets/sprites/items.png"
    SDL_Rect     spriteRect = {0, 0, 16, 16};

    // For seeds: which crop ID this plants. Empty for non-seeds.
    std::string  plantsCropId;

    // For tools: which tool type this is (e.g. "cultivator", "hydropulse").
    std::string  toolType;
    int          maxDurability = -1; // max charges (-1 = no durability tracking)
};

// Loads and provides read-only access to item definitions.
// One global instance, initialized at startup.
class ItemDatabase {
public:
    // Load from JSON file. Returns false on parse error. Logs via spdlog.
    bool load(const std::string& path);

    // Lookup by item ID. Returns nullptr if not found.
    const ItemDefinition* find(const std::string& id) const;

    // All loaded definitions.
    const std::unordered_map<std::string, ItemDefinition>& all() const { return m_items; }

private:
    std::unordered_map<std::string, ItemDefinition> m_items;
};

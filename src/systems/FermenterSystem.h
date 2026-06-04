#pragma once

#include "ecs/Registry.h"

class TileMap;
class TimeSystem;
class ItemDatabase;

// Manages fermenter building entities. Spawns the fermenter from the map,
// handles fermentation start/collect, and ticks day countdown via onNewDay.
//
// Phase 2: hardcoded glowwheat → glowbrew recipe.
// TODO: move to recipes.json in Phase 3
class FermenterSystem {
public:
    void init(Registry& registry, const TileMap& tileMap,
              TimeSystem& time, const ItemDatabase& itemDb);

    // Start fermentation: consume 5 glowwheat from player, begin 2-day countdown.
    // Returns true on success, false if player lacks ingredients or fermenter is busy.
    bool tryStart(Registry& registry, Entity fermenter, Entity player);

    // Collect finished product: add 1 glowbrew to player inventory.
    // Returns true on success, false if not complete or inventory full.
    bool tryCollect(Registry& registry, Entity fermenter, Entity player);

private:
    const ItemDatabase* m_itemDb = nullptr;

    // TODO: move to recipes.json in Phase 3
    static constexpr int    REQUIRED_INPUT_QTY = 5;
    static constexpr int    PROCESSING_DAYS    = 2;
    static constexpr char   INPUT_ITEM_ID[]    = "glowwheat";
    static constexpr char   OUTPUT_ITEM_ID[]   = "glowbrew";
    static constexpr int    OUTPUT_QTY         = 1;
};

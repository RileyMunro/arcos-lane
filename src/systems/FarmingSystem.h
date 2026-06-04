#pragma once

#include <string>

#include "ecs/Registry.h"

class TileMap;
class TimeSystem;
class CropDatabase;
class ItemDatabase;
struct SDL_Renderer;
struct InventorySlot;

// Manages the farm grid: tilling, watering, planting, crop growth, and
// rendering of farm-tile overlays. One farm entity per map (owns the grid).
//
// Crop definitions are loaded from data/crops.json via CropDatabase.
// Tool dispatch is handled by PlayerActionSystem, which calls the try* methods.
class FarmingSystem {
public:
    // Create the farm entity from the map's "farm_plot" object.
    // Registers onNewDay callback for crop growth + watered reset.
    // Must be called BEFORE EnergySystem::init() so callbacks fire in order.
    void init(Registry& registry, const TileMap& tileMap,
              TimeSystem& timeSystem, const CropDatabase& cropDb,
              const ItemDatabase& itemDb);

    // Draw semi-transparent overlays for tilled/watered/crop tiles.
    // Call between TileMap::render() and RenderSystem to appear under entities.
    void render(Registry& registry, SDL_Renderer* renderer,
                float cameraX, float cameraY);

    // Debug overlay: "Farm: 3 tilled, 2 watered, 1 crop | Tool: Cultivator"
    static std::string formatDebug(Registry& registry);

    // --- Action methods (called by PlayerActionSystem) ---

    // Convert the player's facing direction into farm-grid coordinates.
    // Returns true if the faced tile is within the grid bounds.
    bool getFacingTile(Registry& registry, int& outCol, int& outRow) const;

    // Returns true if the farm grid is active (farm_plot found in map).
    bool isActive() const { return m_farmEntity != NULL_ENTITY; }

    // Till untilled ground at (col, row). Drains energy. Returns true on success.
    bool tryTill(Registry& registry, int col, int row);

    // Water tilled ground at (col, row). Drains energy and slot durability.
    // Returns true on success.
    bool tryWater(Registry& registry, int col, int row, InventorySlot& slot);

    // Harvest mature crop at (col, row). Adds item to inventory. Returns true on success.
    bool tryHarvest(Registry& registry, int col, int row);

    // Plant a seed on tilled empty tile at (col, row). Consumes seed from inventory.
    // Returns true on success.
    bool tryPlant(Registry& registry, int col, int row, const std::string& seedItemId);

    // Clear a dead crop at (col, row). No energy cost. Returns true if cleared.
    bool tryClearDead(Registry& registry, int col, int row);

private:
    Entity              m_farmEntity = NULL_ENTITY;
    const CropDatabase* m_cropDb     = nullptr;
    const ItemDatabase* m_itemDb     = nullptr;
    const TimeSystem*   m_time       = nullptr;
};

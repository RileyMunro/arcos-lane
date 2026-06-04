#include "systems/FarmingSystem.h"

#include <SDL.h>
#include <spdlog/spdlog.h>

#include "ecs/Components.h"
#include "systems/EnergySystem.h"
#include "systems/InventorySystem.h"
#include "world/CropDatabase.h"
#include "world/ItemDatabase.h"
#include "world/TileMap.h"
#include "world/TimeSystem.h"

// ---------------------------------------------------------------------------
// Helpers — keep components method-free, access grid with free functions.
// ---------------------------------------------------------------------------

static FarmTile& tileAt(FarmGridComponent& fg, int col, int row) {
    return fg.tiles[row * fg.gridWidth + col];
}

static const FarmTile& tileAtConst(const FarmGridComponent& fg, int col, int row) {
    return fg.tiles[row * fg.gridWidth + col];
}

static void resetCrop(FarmTile& tile) {
    tile.cropId.clear();
    tile.growthStage = 0;
    tile.totalStages = 0;
    tile.waterLevel  = 0.0f;
    tile.dead        = false;
    tile.daysAlive   = 0;
    tile.daysWatered = 0;
}

// Quality value multipliers: Q0=1.0x, Q1=1.25x, Q2=1.5x, Q3=2.0x
static constexpr float QUALITY_MULT[] = {1.0f, 1.25f, 1.5f, 2.0f};

// ---------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------

void FarmingSystem::init(Registry& registry, const TileMap& tileMap,
                         TimeSystem& timeSystem, const CropDatabase& cropDb,
                         const ItemDatabase& itemDb) {
    m_cropDb = &cropDb;
    m_itemDb = &itemDb;
    m_time   = &timeSystem;

    const MapObject* plot = tileMap.findObject("farm_plot");
    if (!plot) {
        spdlog::warn("FarmingSystem: no 'farm_plot' object in map — farming disabled");
        return;
    }

    int gw = static_cast<int>(plot->width)  / tileMap.tileWidth();
    int gh = static_cast<int>(plot->height) / tileMap.tileHeight();

    m_farmEntity = registry.create();
    auto& fg = registry.emplace<FarmGridComponent>(m_farmEntity);
    fg.gridWidth  = gw;
    fg.gridHeight = gh;
    fg.originX    = plot->x;
    fg.originY    = plot->y;
    fg.tiles.resize(gw * gh);

    spdlog::info("FarmingSystem: {}x{} grid at ({}, {})",
                 gw, gh, fg.originX, fg.originY);

    // Register onNewDay: advance crop growth, then reset watered flags.
    // Must fire before EnergySystem's onNewDay (registration order matters).
    timeSystem.onNewDay([this, &registry](const TimeState& ts) {
        if (m_farmEntity == NULL_ENTITY) return;
        auto& fg = registry.get<FarmGridComponent>(m_farmEntity);
        const std::string currentSeason = TimeSystem::seasonName(ts.season);

        // First pass: process crop growth, watering, season checks, death.
        for (auto& tile : fg.tiles) {
            if (tile.cropId.empty() || tile.dead) continue;

            tile.daysAlive++;

            // Season check: crop dies if current season not in allowed list.
            const CropDefinition* def = m_cropDb->find(tile.cropId);
            if (def) {
                bool seasonOk = false;
                for (const auto& s : def->seasons) {
                    if (s == currentSeason) { seasonOk = true; break; }
                }
                if (!seasonOk) {
                    tile.dead = true;
                    spdlog::debug("Crop '{}' died: wrong season ({})",
                                  tile.cropId, currentSeason);
                    continue;
                }
            }

            // Water level tracking.
            if (tile.watered) {
                tile.daysWatered++;
                tile.waterLevel = 1.0f;
            } else {
                tile.waterLevel -= 0.3f;
                if (tile.waterLevel < 0.0f) tile.waterLevel = 0.0f;
            }

            // Death from dehydration.
            if (tile.waterLevel <= 0.0f) {
                tile.dead = true;
                spdlog::debug("Crop '{}' died: dehydration", tile.cropId);
                continue;
            }

            // Growth: advance stage if watered.
            if (tile.watered && tile.growthStage < tile.totalStages) {
                tile.growthStage++;
                if (tile.growthStage >= tile.totalStages) {
                    spdlog::debug("Crop '{}' is now harvest-ready!", tile.cropId);
                }
            }
        }

        // Second pass: reset watered on all tilled tiles.
        for (auto& tile : fg.tiles) {
            tile.watered = false;
        }
    });
}

// ---------------------------------------------------------------------------
// Action methods — called by PlayerActionSystem
// ---------------------------------------------------------------------------

bool FarmingSystem::tryTill(Registry& registry, int col, int row) {
    auto& fg   = registry.get<FarmGridComponent>(m_farmEntity);
    auto& tile = tileAt(fg, col, row);

    if (!tile.tilled) {
        if (EnergySystem::drain(registry, EnergySystem::COST_TILL)) {
            tile.tilled = true;
            spdlog::debug("Tilled farm tile ({}, {})", col, row);
            return true;
        }
    }
    return false;
}

bool FarmingSystem::tryWater(Registry& registry, int col, int row,
                              InventorySlot& slot) {
    auto& fg   = registry.get<FarmGridComponent>(m_farmEntity);
    auto& tile = tileAt(fg, col, row);

    if (!tile.tilled || tile.watered) return false;

    // Check hydropulse charges.
    if (slot.durability == 0) {
        spdlog::debug("Hydropulse empty — refill at a water source");
        return false;
    }

    if (EnergySystem::drain(registry, EnergySystem::COST_WATER)) {
        tile.watered = true;

        // Drain one charge if the tool uses durability.
        if (slot.durability > 0) {
            slot.durability--;
            spdlog::debug("Watered farm tile ({}, {}) — {} charges remaining",
                          col, row, slot.durability);
        } else {
            spdlog::debug("Watered farm tile ({}, {})", col, row);
        }
        return true;
    }
    return false;
}

bool FarmingSystem::tryHarvest(Registry& registry, int col, int row) {
    auto& fg   = registry.get<FarmGridComponent>(m_farmEntity);
    auto& tile = tileAt(fg, col, row);

    if (tile.cropId.empty() || tile.dead) return false;
    if (tile.growthStage < tile.totalStages) return false;

    if (EnergySystem::drain(registry, EnergySystem::COST_HARVEST)) {
        // Quality calculation.
        int q = 0;
        if (tile.daysWatered >= tile.daysAlive && tile.daysAlive > 0) {
            q = 1; // watered every day
            if (tile.daysAlive == tile.totalStages) {
                q = 2; // harvested on first ready day
            }
        }

        const CropDefinition* def = m_cropDb->find(tile.cropId);
        int value = def ? def->baseValue : 0;
        int finalValue = static_cast<int>(value * QUALITY_MULT[q]);

        spdlog::info("Harvested {} (Q{}) worth {} credits at ({}, {})",
                     tile.cropId, q, finalValue, col, row);

        // Add harvested crop to player inventory.
        Entity playerEntity = NULL_ENTITY;
        auto playerView = registry.view<PlayerTag, Inventory>();
        for (auto entity : playerView) {
            playerEntity = entity;
            break;
        }

        if (playerEntity != NULL_ENTITY && m_itemDb) {
            int overflow = InventorySystem::addItem(
                registry, playerEntity, tile.cropId, 1, q, *m_itemDb);
            if (overflow > 0) {
                spdlog::warn("Inventory full — {} dropped!", tile.cropId);
            }
        }

        resetCrop(tile);
        // Tile stays tilled for replanting.
        return true;
    }
    return false;
}

bool FarmingSystem::tryPlant(Registry& registry, int col, int row,
                              const std::string& seedItemId) {
    auto& fg   = registry.get<FarmGridComponent>(m_farmEntity);
    auto& tile = tileAt(fg, col, row);

    if (!tile.tilled || !tile.cropId.empty() || tile.dead) return false;

    const ItemDefinition* itemDef = m_itemDb ? m_itemDb->find(seedItemId) : nullptr;
    if (!itemDef || itemDef->category != ItemCategory::Seed
        || itemDef->plantsCropId.empty()) {
        return false;
    }

    const CropDefinition* cropDef = m_cropDb->find(itemDef->plantsCropId);
    if (!cropDef) return false;

    // Season check.
    const std::string season = TimeSystem::seasonName(m_time->state().season);
    bool seasonOk = false;
    for (const auto& s : cropDef->seasons) {
        if (s == season) { seasonOk = true; break; }
    }

    if (!seasonOk) {
        spdlog::debug("Cannot plant {} in season '{}'",
                      itemDef->plantsCropId, season);
        return false;
    }

    // Consume 1 seed from inventory.
    Entity playerEntity = NULL_ENTITY;
    auto playerView = registry.view<PlayerTag, Inventory>();
    for (auto entity : playerView) {
        playerEntity = entity;
        break;
    }

    if (playerEntity == NULL_ENTITY) return false;

    if (InventorySystem::removeItem(registry, playerEntity, seedItemId, 1)) {
        tile.cropId      = cropDef->id;
        tile.totalStages = cropDef->growthDays;
        tile.growthStage = 0;
        tile.waterLevel  = 0.5f;
        tile.dead        = false;
        tile.daysAlive   = 0;
        tile.daysWatered = 0;
        spdlog::debug("Planted {} at ({}, {})", cropDef->id, col, row);
        return true;
    }
    return false;
}

bool FarmingSystem::tryClearDead(Registry& registry, int col, int row) {
    auto& fg   = registry.get<FarmGridComponent>(m_farmEntity);
    auto& tile = tileAt(fg, col, row);

    if (tile.dead && !tile.cropId.empty()) {
        spdlog::debug("Cleared dead crop '{}' at ({}, {})", tile.cropId, col, row);
        resetCrop(tile);
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// getFacingTile — compute which farm tile the player is looking at
// ---------------------------------------------------------------------------

bool FarmingSystem::getFacingTile(Registry& registry, int& outCol, int& outRow) const {
    auto playerView = registry.view<PlayerTag, Transform, Facing>();
    for (auto entity : playerView) {
        const auto& tf   = playerView.get<Transform>(entity);
        const auto& face = playerView.get<Facing>(entity);

        // Player center (16x16 sprite).
        float cx = tf.x + 8.0f;
        float cy = tf.y + 8.0f;

        // One tile ahead in the facing direction.
        float targetX = cx;
        float targetY = cy;
        switch (face.dir) {
        case Direction::Up:    targetY -= 16.0f; break;
        case Direction::Down:  targetY += 16.0f; break;
        case Direction::Left:  targetX -= 16.0f; break;
        case Direction::Right: targetX += 16.0f; break;
        }

        // Convert to farm-grid local coords.
        const auto& fg = registry.get<FarmGridComponent>(m_farmEntity);
        int c = static_cast<int>((targetX - fg.originX) / 16.0f);
        int r = static_cast<int>((targetY - fg.originY) / 16.0f);

        if (c < 0 || c >= fg.gridWidth || r < 0 || r >= fg.gridHeight) {
            return false;
        }

        outCol = c;
        outRow = r;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Render — colored rectangle overlays
// ---------------------------------------------------------------------------

void FarmingSystem::render(Registry& registry, SDL_Renderer* renderer,
                           float cameraX, float cameraY) {
    if (m_farmEntity == NULL_ENTITY) return;

    const auto& fg = registry.get<FarmGridComponent>(m_farmEntity);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    for (int row = 0; row < fg.gridHeight; ++row) {
        for (int col = 0; col < fg.gridWidth; ++col) {
            const auto& tile = tileAtConst(fg, col, row);
            if (!tile.tilled) continue;

            int sx = static_cast<int>(fg.originX + col * 16 - cameraX);
            int sy = static_cast<int>(fg.originY + row * 16 - cameraY);

            // Skip offscreen tiles.
            if (sx < -16 || sx > 400 || sy < -16 || sy > 200) continue;

            // Base soil overlay.
            if (tile.watered) {
                SDL_SetRenderDrawColor(renderer, 60, 80, 120, 120);
            } else {
                SDL_SetRenderDrawColor(renderer, 101, 67, 33, 120);
            }
            SDL_Rect soilRect = {sx, sy, 16, 16};
            SDL_RenderFillRect(renderer, &soilRect);

            // Crop overlay on top of soil.
            if (!tile.cropId.empty()) {
                if (tile.dead) {
                    // Dead: brownish-red wilted overlay.
                    SDL_SetRenderDrawColor(renderer, 140, 60, 30, 160);
                    SDL_Rect cropRect = {sx + 2, sy + 2, 12, 12};
                    SDL_RenderFillRect(renderer, &cropRect);
                } else if (tile.growthStage >= tile.totalStages) {
                    // Harvest-ready: bright green.
                    SDL_SetRenderDrawColor(renderer, 80, 220, 40, 160);
                    SDL_Rect cropRect = {sx + 1, sy + 1, 14, 14};
                    SDL_RenderFillRect(renderer, &cropRect);
                } else {
                    // Growing: size scales with stage progress.
                    SDL_SetRenderDrawColor(renderer, 40, 160, 40, 100);
                    float ratio = (tile.totalStages > 0)
                        ? static_cast<float>(tile.growthStage) / tile.totalStages
                        : 0.0f;
                    int size = 4 + static_cast<int>(10.0f * ratio);
                    int offset = (16 - size) / 2;
                    SDL_Rect cropRect = {sx + offset, sy + offset, size, size};
                    SDL_RenderFillRect(renderer, &cropRect);
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Debug
// ---------------------------------------------------------------------------

std::string FarmingSystem::formatDebug(Registry& registry) {
    auto view = registry.view<FarmGridComponent>();
    for (auto entity : view) {
        const auto& fg = view.get<FarmGridComponent>(entity);

        int tilled = 0, watered = 0, crops = 0, ready = 0, dead = 0;
        for (const auto& tile : fg.tiles) {
            if (tile.tilled)                                                  ++tilled;
            if (tile.watered)                                                 ++watered;
            if (!tile.cropId.empty())                                         ++crops;
            if (!tile.cropId.empty() && !tile.dead
                && tile.growthStage >= tile.totalStages)                      ++ready;
            if (tile.dead)                                                    ++dead;
        }

        // Get equipped item name and durability from inventory hotbar.
        std::string equippedName = "Empty";
        auto playerView = registry.view<PlayerTag, Inventory>();
        for (auto pe : playerView) {
            const auto& inv = playerView.get<Inventory>(pe);
            const auto& slot = inv.slots[inv.selectedSlot];
            if (!slot.itemId.empty()) {
                equippedName = slot.itemId;
                if (slot.durability >= 0) {
                    equippedName += " [" + std::to_string(slot.durability) + "]";
                }
            }
            break;
        }

        return "Farm: " + std::to_string(tilled) + " tilled, "
             + std::to_string(watered) + " watered, "
             + std::to_string(crops) + " crops ("
             + std::to_string(ready) + " ready, "
             + std::to_string(dead) + " dead) | Equipped: " + equippedName;
    }
    return "Farm: none";
}

#include "systems/PlayerActionSystem.h"

#include <spdlog/spdlog.h>

#include "ecs/Components.h"
#include "input/InputSystem.h"
#include "systems/EnergySystem.h"
#include "systems/FarmingSystem.h"
#include "systems/InteractSystem.h"
#include "ui/FermenterUI.h"
#include "world/ItemDatabase.h"
#include "world/TileMap.h"
#include "world/TimeSystem.h"

void PlayerActionSystem::init(const ItemDatabase& itemDb, FarmingSystem& farming,
                               const TileMap& tileMap, InteractSystem& interact,
                               EnergySystem& energy, TimeSystem& time,
                               FermenterUI& fermenterUI) {
    m_itemDb      = &itemDb;
    m_farming     = &farming;
    m_tileMap     = &tileMap;
    m_interact    = &interact;
    m_energy      = &energy;
    m_time        = &time;
    m_fermenterUI = &fermenterUI;
}

void PlayerActionSystem::update(Registry& registry, const InputSystem& input) {
    if (!input.isPressed(Action::Interact)) return;

    // Find the player entity and their equipped item.
    Entity playerEntity = NULL_ENTITY;
    InventorySlot* equippedSlot = nullptr;

    auto playerView = registry.view<PlayerTag, Inventory>();
    for (auto entity : playerView) {
        auto& inv = playerView.get<Inventory>(entity);
        equippedSlot = &inv.slots[inv.selectedSlot];
        playerEntity = entity;
        break;
    }

    if (playerEntity == NULL_ENTITY || !equippedSlot) return;

    const std::string& equippedItemId = equippedSlot->itemId;

    // Look up item definition for category/toolType dispatch.
    const ItemDefinition* itemDef = nullptr;
    if (!equippedItemId.empty() && m_itemDb) {
        itemDef = m_itemDb->find(equippedItemId);
    }

    // --- Farm tile interactions ---
    if (m_farming && m_farming->isActive()) {
        int col = 0, row = 0;
        if (m_farming->getFacingTile(registry, col, row)) {
            // Dead crop clearing works with any equipped item (no energy cost).
            if (m_farming->tryClearDead(registry, col, row)) {
                return;
            }

            if (itemDef) {
                if (itemDef->category == ItemCategory::Tool) {
                    // Dispatch by toolType.
                    if (itemDef->toolType == "cultivator") {
                        m_farming->tryTill(registry, col, row);
                        return;
                    }
                    if (itemDef->toolType == "hydropulse") {
                        m_farming->tryWater(registry, col, row, *equippedSlot);
                        return;
                    }
                    if (itemDef->toolType == "harvester_gauntlet") {
                        m_farming->tryHarvest(registry, col, row);
                        return;
                    }
                } else if (itemDef->category == ItemCategory::Seed) {
                    m_farming->tryPlant(registry, col, row, equippedItemId);
                    return;
                }
            }
        }
    }

    // --- World entity interactions via InteractSystem ---
    if (m_interact) {
        Entity target = m_interact->findNearest(registry, playerEntity);
        if (target != NULL_ENTITY && registry.all_of<Interactable>(target)) {
            const auto& ia = registry.get<Interactable>(target);

            if (ia.type == "water_source") {
                // Refill hydropulse if equipped.
                if (itemDef && itemDef->toolType == "hydropulse") {
                    equippedSlot->durability = itemDef->maxDurability;
                    spdlog::info("Hydropulse refilled to {} charges",
                                 itemDef->maxDurability);
                }
                return;
            }

            if (ia.type == "bed") {
                if (m_energy && m_time) {
                    m_energy->triggerSleep(registry, *m_time);
                }
                return;
            }

            if (ia.type == "fermenter") {
                if (m_fermenterUI) {
                    m_fermenterUI->open(target);
                }
                return;
            }
        }
    }
}

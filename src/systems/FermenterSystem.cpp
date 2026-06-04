#include "systems/FermenterSystem.h"

#include <spdlog/spdlog.h>

#include "ecs/Components.h"
#include "systems/InventorySystem.h"
#include "world/ItemDatabase.h"
#include "world/TileMap.h"
#include "world/TimeSystem.h"

void FermenterSystem::init(Registry& registry, const TileMap& tileMap,
                            TimeSystem& time, const ItemDatabase& itemDb) {
    m_itemDb = &itemDb;

    // Spawn fermenter entity from map object.
    const MapObject* obj = tileMap.findObject("fermenter");
    if (!obj) {
        spdlog::warn("FermenterSystem: no 'fermenter' object in map — fermenter disabled");
        return;
    }

    Entity e = registry.create();
    registry.emplace<Transform>(e,
                                 obj->x + obj->width / 2.0f,
                                 obj->y + obj->height / 2.0f);
    registry.emplace<Interactable>(e, 20.0f, std::string("fermenter"));
    registry.emplace<FermenterData>(e);

    spdlog::info("FermenterSystem: spawned fermenter at ({}, {})", obj->x, obj->y);

    // Register onNewDay callback to tick fermentation countdown.
    time.onNewDay([&registry](const TimeState&) {
        auto view = registry.view<FermenterData>();
        for (auto entity : view) {
            auto& fd = view.get<FermenterData>(entity);
            if (fd.inputItemId.empty() || fd.complete) continue;

            if (fd.daysRemaining > 0) {
                fd.daysRemaining--;
                if (fd.daysRemaining <= 0) {
                    fd.complete = true;
                    spdlog::info("Fermenter: fermentation complete!");
                }
            }
        }
    });
}

bool FermenterSystem::tryStart(Registry& registry, Entity fermenter, Entity player) {
    if (!registry.valid(fermenter) || !registry.valid(player)) return false;

    auto& fd = registry.get<FermenterData>(fermenter);

    // Fermenter must be empty.
    if (!fd.inputItemId.empty()) {
        spdlog::debug("Fermenter: already in use");
        return false;
    }

    // Check player has enough glowwheat.
    if (!InventorySystem::hasItem(registry, player, INPUT_ITEM_ID, REQUIRED_INPUT_QTY)) {
        spdlog::debug("Fermenter: player lacks {} {}", REQUIRED_INPUT_QTY, INPUT_ITEM_ID);
        return false;
    }

    // Determine quality: use the lowest quality among the glowwheat stacks consumed.
    int quality = 3; // start at max, find the min
    auto& inv = registry.get<Inventory>(player);
    int remaining = REQUIRED_INPUT_QTY;
    for (const auto& slot : inv.slots) {
        if (slot.itemId == INPUT_ITEM_ID && slot.quantity > 0) {
            quality = std::min(quality, slot.quality);
            remaining -= slot.quantity;
            if (remaining <= 0) break;
        }
    }

    // Consume the input.
    InventorySystem::removeItem(registry, player, INPUT_ITEM_ID, REQUIRED_INPUT_QTY);

    // Start fermentation.
    fd.inputItemId   = INPUT_ITEM_ID;
    fd.inputQuantity = REQUIRED_INPUT_QTY;
    fd.inputQuality  = quality;
    fd.daysRemaining = PROCESSING_DAYS;
    fd.complete      = false;

    spdlog::info("Fermenter: started — {} {} (quality {}), {} days",
                 REQUIRED_INPUT_QTY, INPUT_ITEM_ID, quality, PROCESSING_DAYS);
    return true;
}

bool FermenterSystem::tryCollect(Registry& registry, Entity fermenter, Entity player) {
    if (!registry.valid(fermenter) || !registry.valid(player)) return false;

    auto& fd = registry.get<FermenterData>(fermenter);

    if (!fd.complete) {
        spdlog::debug("Fermenter: not complete yet");
        return false;
    }

    // Add output to player inventory.
    int overflow = InventorySystem::addItem(
        registry, player, OUTPUT_ITEM_ID, OUTPUT_QTY, fd.inputQuality,
        *m_itemDb);

    if (overflow > 0) {
        spdlog::warn("Fermenter: inventory full — {} {} lost!", overflow, OUTPUT_ITEM_ID);
    }

    spdlog::info("Fermenter: collected {} {} (quality {})",
                 OUTPUT_QTY, OUTPUT_ITEM_ID, fd.inputQuality);

    // Reset fermenter.
    fd.inputItemId.clear();
    fd.inputQuantity = 0;
    fd.inputQuality  = 0;
    fd.daysRemaining = 0;
    fd.complete      = false;

    return true;
}

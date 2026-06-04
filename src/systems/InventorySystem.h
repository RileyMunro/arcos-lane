#pragma once

#include <string>

#include "ecs/Registry.h"

class ItemDatabase;
struct InventorySlot;

// Static helper methods for inventory operations.
// Follows the EnergySystem::drain() pattern — no instance state needed.
class InventorySystem {
public:
    // Add items to an entity's inventory. Stacks into existing matching slots
    // (same itemId + quality) first, then uses empty slots.
    // Returns the number of items that could NOT be added (0 = all added).
    static int addItem(Registry& reg, Entity entity,
                       const std::string& itemId, int qty, int quality,
                       const ItemDatabase& itemDb);

    // Remove qty of itemId from inventory. Removes from highest-index slots first.
    // Returns true if the full quantity was removed.
    static bool removeItem(Registry& reg, Entity entity,
                           const std::string& itemId, int qty);

    // Check if entity has at least qty of itemId (any quality).
    static bool hasItem(Registry& reg, Entity entity,
                        const std::string& itemId, int qty = 1);

    // Total count of itemId across all slots (all qualities).
    static int getCount(Registry& reg, Entity entity,
                        const std::string& itemId);

    // Get the item in the currently selected hotbar slot.
    static const InventorySlot& getSelectedSlot(Registry& reg, Entity entity);

    // Debug overlay string: "Inv: cultivator x1 | glowwheat_seed x15 | 36 empty"
    static std::string formatDebug(Registry& reg);
};

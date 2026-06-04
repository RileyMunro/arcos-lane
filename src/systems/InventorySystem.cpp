#include "systems/InventorySystem.h"

#include <spdlog/spdlog.h>

#include "ecs/Components.h"
#include "world/ItemDatabase.h"

// Sentinel returned when no inventory exists on the entity.
static const InventorySlot EMPTY_SLOT{};

int InventorySystem::addItem(Registry& reg, Entity entity,
                              const std::string& itemId, int qty, int quality,
                              const ItemDatabase& itemDb) {
    if (!reg.all_of<Inventory>(entity)) return qty;

    auto& inv = reg.get<Inventory>(entity);

    // Look up stack size from item database.
    int stackSize = 99;
    const ItemDefinition* def = itemDb.find(itemId);
    if (def) {
        stackSize = def->stackSize;
    }

    // First pass: fill existing matching stacks (same itemId + quality).
    for (auto& slot : inv.slots) {
        if (qty <= 0) break;
        if (slot.itemId == itemId && slot.quality == quality) {
            int room = stackSize - slot.quantity;
            if (room > 0) {
                int add = (qty < room) ? qty : room;
                slot.quantity += add;
                qty -= add;
            }
        }
    }

    // Second pass: place remaining into empty slots.
    for (auto& slot : inv.slots) {
        if (qty <= 0) break;
        if (slot.itemId.empty()) {
            int add = (qty < stackSize) ? qty : stackSize;
            slot.itemId    = itemId;
            slot.quantity   = add;
            slot.quality    = quality;
            slot.durability = def ? def->maxDurability : -1;
            qty -= add;
        }
    }

    if (qty > 0) {
        spdlog::warn("Inventory full: {} x{} could not be added", itemId, qty);
    }

    return qty;
}

bool InventorySystem::removeItem(Registry& reg, Entity entity,
                                  const std::string& itemId, int qty) {
    if (!reg.all_of<Inventory>(entity)) return false;

    // Check if we have enough first.
    if (getCount(reg, entity, itemId) < qty) return false;

    auto& inv = reg.get<Inventory>(entity);

    // Remove from highest-index slots first.
    for (int i = Inventory::TOTAL_SLOTS - 1; i >= 0 && qty > 0; --i) {
        auto& slot = inv.slots[i];
        if (slot.itemId == itemId) {
            int remove = (qty < slot.quantity) ? qty : slot.quantity;
            slot.quantity -= remove;
            qty -= remove;
            if (slot.quantity <= 0) {
                slot.itemId.clear();
                slot.quantity   = 0;
                slot.quality    = 0;
                slot.durability = -1;
            }
        }
    }

    return qty == 0;
}

bool InventorySystem::hasItem(Registry& reg, Entity entity,
                               const std::string& itemId, int qty) {
    return getCount(reg, entity, itemId) >= qty;
}

int InventorySystem::getCount(Registry& reg, Entity entity,
                               const std::string& itemId) {
    if (!reg.all_of<Inventory>(entity)) return 0;

    const auto& inv = reg.get<Inventory>(entity);
    int total = 0;
    for (const auto& slot : inv.slots) {
        if (slot.itemId == itemId) {
            total += slot.quantity;
        }
    }
    return total;
}

const InventorySlot& InventorySystem::getSelectedSlot(Registry& reg, Entity entity) {
    if (!reg.all_of<Inventory>(entity)) return EMPTY_SLOT;

    const auto& inv = reg.get<Inventory>(entity);
    return inv.slots[inv.selectedSlot];
}

std::string InventorySystem::formatDebug(Registry& reg) {
    auto view = reg.view<PlayerTag, Inventory>();
    for (auto entity : view) {
        const auto& inv = view.get<Inventory>(entity);

        std::string result = "Inv: ";
        int empty = 0;
        bool first = true;

        for (const auto& slot : inv.slots) {
            if (slot.itemId.empty()) {
                ++empty;
                continue;
            }
            if (!first) result += " | ";
            first = false;
            result += slot.itemId + " x" + std::to_string(slot.quantity);
            if (slot.quality > 0) {
                result += " Q" + std::to_string(slot.quality);
            }
        }

        result += " | " + std::to_string(empty) + " empty";
        result += " | Slot: " + std::to_string(inv.selectedSlot);
        return result;
    }
    return "Inv: none";
}

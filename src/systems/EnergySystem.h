#pragma once

#include <string>

#include "ecs/Registry.h"

class TimeSystem;

// Manages player energy / stamina. Hooks into TimeSystem for the 02:00
// auto-pass-out and provides drain/restore helpers for other systems.
//
// Energy only exists on the player entity (PlayerTag + Energy).
// Farming actions (Phase 2.3+) call EnergySystem::drain() to deduct costs.
class EnergySystem {
public:
    // Energy cost constants for farming actions (used by future systems).
    static constexpr int COST_TILL    = 2;
    static constexpr int COST_WATER   = 1;
    static constexpr int COST_HARVEST = 1;
    static constexpr int COST_ATTACK  = 3;

    // Register TimeSystem callbacks. Call once after TimeSystem is constructed.
    void init(TimeSystem& time);

    // Per-tick update: checks for energy-zero pass-out and 02:00 auto-passout.
    void update(Registry& registry, TimeSystem& time);

    // Drain energy by amount. Returns false if player has insufficient energy.
    static bool drain(Registry& registry, int amount);

    // Restore energy by amount (capped at effective max).
    static void restore(Registry& registry, int amount);

    // Format for debug overlay: "Energy: 75 / 100 (max 80)"
    static std::string formatDebug(Registry& registry);

    // Advance to 06:00 next morning, restore full energy, clear penalty.
    // Public so PlayerActionSystem can call it when the player interacts with a bed.
    void triggerSleep(Registry& registry, TimeSystem& time);

private:
    // Advance to 06:00 next morning with pass-out penalty.
    void triggerPassOut(Registry& registry, TimeSystem& time);

    bool m_passedOutThisNight = false; // prevents re-triggering within same night
};

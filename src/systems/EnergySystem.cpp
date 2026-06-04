#include "systems/EnergySystem.h"

#include <algorithm>
#include <cmath>

#include <spdlog/spdlog.h>

#include "ecs/Components.h"
#include "world/TimeSystem.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Returns the effective max energy after penalty (e.g. 80 if penalty = 0.8).
static int effectiveMax(const Energy& e) {
    return static_cast<int>(e.max * e.penalty);
}

// ---------------------------------------------------------------------------
// Init -- register TimeSystem callbacks
// ---------------------------------------------------------------------------

void EnergySystem::init(TimeSystem& time) {
    // 02:00 auto-pass-out: if the player hasn't slept and it's 2am, force it.
    time.onNewHour([this](const TimeState& t) {
        if (static_cast<int>(t.hour) == 2) {
            // Flag set -- triggerPassOut is called from update() next tick
            // because we need registry + time refs that callbacks don't carry.
            // Instead we use a flag so update() can handle it.
            // (Callbacks only receive const TimeState&.)
        }
    });

    // Reset the pass-out guard each new day so it can trigger again next night.
    time.onNewDay([this](const TimeState&) {
        m_passedOutThisNight = false;
    });
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

void EnergySystem::update(Registry& registry, TimeSystem& time) {
    auto view = registry.view<PlayerTag, Energy>();
    if (view.size_hint() == 0) return;

    auto entity = view.front();
    auto& energy = view.get<Energy>(entity);
    const auto& ts = time.state();

    // --- 02:00 auto-pass-out check ---
    int currentHour = static_cast<int>(ts.hour);
    if (currentHour >= 2 && currentHour < 6 && !m_passedOutThisNight) {
        spdlog::info("It's past 2am -- you collapse from exhaustion.");
        triggerPassOut(registry, time);
        return;
    }

    // --- Energy-zero pass-out ---
    if (energy.current <= 0 && !m_passedOutThisNight) {
        spdlog::info("You pushed too hard. You feel groggy.");
        triggerPassOut(registry, time);
        return;
    }
}

// ---------------------------------------------------------------------------
// Drain / Restore
// ---------------------------------------------------------------------------

bool EnergySystem::drain(Registry& registry, int amount) {
    auto view = registry.view<PlayerTag, Energy>();
    for (auto entity : view) {
        auto& e = view.get<Energy>(entity);
        e.current = std::max(0, e.current - amount);
        spdlog::debug("Energy drained by {} -> {}/{}", amount, e.current, effectiveMax(e));
        return true;
    }
    return false;
}

void EnergySystem::restore(Registry& registry, int amount) {
    auto view = registry.view<PlayerTag, Energy>();
    for (auto entity : view) {
        auto& e = view.get<Energy>(entity);
        e.current = std::min(effectiveMax(e), e.current + amount);
        break;
    }
}

// ---------------------------------------------------------------------------
// Pass-out / Sleep
// ---------------------------------------------------------------------------

void EnergySystem::triggerPassOut(Registry& registry, TimeSystem& time) {
    auto view = registry.view<PlayerTag, Energy>();
    for (auto entity : view) {
        auto& e = view.get<Energy>(entity);

        // Apply penalty for next day.
        e.penalty = 0.8f;
        e.current = effectiveMax(e); // restore to penalized max

        // Snap time to 06:00 next morning.
        auto& ts = time.state();
        ts.hour = 6.0f;
        ts.day++;
        if (ts.day > TimeSystem::DAYS_PER_SEASON) {
            ts.day = 1;
            ts.season++;
            if (ts.season >= TimeSystem::SEASONS_PER_YEAR) {
                ts.season = 0;
                ts.year++;
            }
        }

        // Fire day callbacks (crop growth, watered reset, etc.)
        time.fireDayCallbacks();

        // Reset guard so pass-out can trigger again next night.
        m_passedOutThisNight = false;

        spdlog::info("Passed out -- woke at Day {}, {} Year {} with {} energy",
                      ts.day, TimeSystem::seasonName(ts.season), ts.year, e.current);
        break;
    }
}

void EnergySystem::triggerSleep(Registry& registry, TimeSystem& time) {
    auto view = registry.view<PlayerTag, Energy>();
    for (auto entity : view) {
        auto& e = view.get<Energy>(entity);

        // Clear penalty and restore to full.
        e.penalty = 1.0f;
        e.current = e.max;

        // Snap time to 06:00 next morning.
        auto& ts = time.state();
        ts.hour = 6.0f;
        ts.day++;
        if (ts.day > TimeSystem::DAYS_PER_SEASON) {
            ts.day = 1;
            ts.season++;
            if (ts.season >= TimeSystem::SEASONS_PER_YEAR) {
                ts.season = 0;
                ts.year++;
            }
        }

        // Fire day callbacks (crop growth, watered reset, etc.)
        time.fireDayCallbacks();

        // Reset guard for new night.
        m_passedOutThisNight = false;

        spdlog::info("Slept well -- woke at Day {}, {} Year {} with full energy",
                      ts.day, TimeSystem::seasonName(ts.season), ts.year);
        break;
    }
}

// ---------------------------------------------------------------------------
// Debug
// ---------------------------------------------------------------------------

std::string EnergySystem::formatDebug(Registry& registry) {
    auto view = registry.view<PlayerTag, Energy>();
    for (auto entity : view) {
        const auto& e = view.get<Energy>(entity);
        int eMax = effectiveMax(e);
        if (eMax != e.max) {
            return "Energy: " + std::to_string(e.current) + " / " + std::to_string(eMax)
                   + " (base " + std::to_string(e.max) + ")";
        }
        return "Energy: " + std::to_string(e.current) + " / " + std::to_string(eMax);
    }
    return "Energy: --";
}

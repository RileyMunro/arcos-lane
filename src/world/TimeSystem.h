#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// Global game clock. Plain struct, NOT an ECS component.
// Managed by TimeSystem. The global clock is not per-entity data.
struct TimeState {
    int   year   = 1;      // 1–5
    int   season = 0;      // 0=spring, 1=summer, 2=autumn, 3=winter
    int   day    = 1;      // 1–7
    float hour   = 6.0f;   // 0.0–23.99 (start at 6am on Day 1)
    bool  paused = false;  // for menus/dialogue (future phases)
};

// Heartbeat of the game simulation. Advances a global clock at
// 1 game-hour per 75 real seconds and fires callbacks on rollovers.
//
// Callback ordering contract: callbacks within each category fire in
// registration order. This matters for Phase 2.3 where crop growth
// must check the `watered` flag before it resets.
class TimeSystem {
public:
    static constexpr float HOUR_RATE       = 1.0f / 75.0f; // hours per real second
    static constexpr int   DAYS_PER_SEASON = 28;
    static constexpr int   SEASONS_PER_YEAR = 4;

    using Callback = std::function<void(const TimeState&)>;

    // Advance the clock by dt real seconds. Fires registered callbacks
    // on hour, day, season, and year boundaries.
    void update(float dt);

    const TimeState& state() const { return m_state; }
    TimeState&       state()       { return m_state; }

    // Register callbacks for time boundaries.
    void onNewHour(Callback cb);
    void onNewDay(Callback cb);
    void onNewSeason(Callback cb);
    void onNewYear(Callback cb);

    // Manually fire day callbacks (for sleep/pass-out time skips).
    void fireDayCallbacks();

    // Returns lowercase season name: "spring", "summer", "autumn", "winter".
    static const char* seasonName(int season);

    // Formatted for debug HUD: "Day 3, Spring, Year 1 — 14:32"
    std::string formatTime() const;

    // RGBA tint for day/night overlay. Alpha 0 means no tint.
    struct TintColor { uint8_t r, g, b, a; };
    TintColor getDayNightTint() const;

private:
    TimeState m_state;

    std::vector<Callback> m_hourCallbacks;
    std::vector<Callback> m_dayCallbacks;
    std::vector<Callback> m_seasonCallbacks;
    std::vector<Callback> m_yearCallbacks;

    int m_lastHour = -1; // previous integer hour for edge detection
};

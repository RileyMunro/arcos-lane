#include "world/TimeSystem.h"

#include <cctype>
#include <cstdio>

#include <spdlog/spdlog.h>

// ---------------------------------------------------------------------------
// Callback registration
// ---------------------------------------------------------------------------

void TimeSystem::onNewHour(Callback cb)   { m_hourCallbacks.push_back(std::move(cb)); }
void TimeSystem::onNewDay(Callback cb)    { m_dayCallbacks.push_back(std::move(cb)); }
void TimeSystem::onNewSeason(Callback cb) { m_seasonCallbacks.push_back(std::move(cb)); }
void TimeSystem::onNewYear(Callback cb)   { m_yearCallbacks.push_back(std::move(cb)); }

void TimeSystem::fireDayCallbacks() {
    for (auto& cb : m_dayCallbacks) cb(m_state);
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

void TimeSystem::update(float dt) {
    if (m_state.paused) return;

    // First-call initialization: seed the edge detector without firing.
    if (m_lastHour < 0) {
        m_lastHour = static_cast<int>(m_state.hour);
    }

    m_state.hour += HOUR_RATE * dt;

    // Hourly callback: detect integer-hour crossing before day rollover.
    int currentIntHour = static_cast<int>(m_state.hour);
    if (currentIntHour != m_lastHour && m_state.hour < 24.0f) {
        for (auto& cb : m_hourCallbacks) cb(m_state);
        m_lastHour = currentIntHour;
    }

    // Day rollover (use while for defensive correctness).
    while (m_state.hour >= 24.0f) {
        m_state.hour -= 24.0f;
        m_lastHour = static_cast<int>(m_state.hour);
        m_state.day++;

        // Season rollover.
        if (m_state.day > DAYS_PER_SEASON) {
            m_state.day = 1;
            m_state.season++;

            // Year rollover.
            if (m_state.season >= SEASONS_PER_YEAR) {
                m_state.season = 0;
                m_state.year++;
                spdlog::info("Year {} has begun", m_state.year);
                for (auto& cb : m_yearCallbacks) cb(m_state);
            }

            spdlog::info("Verdian {} has begun (Year {})",
                         seasonName(m_state.season), m_state.year);
            for (auto& cb : m_seasonCallbacks) cb(m_state);
        }

        // Daily callbacks fire last so subscribers see consistent state
        // (including any new season/year).
        spdlog::debug("New day: Day {}, {}, Year {}",
                      m_state.day, seasonName(m_state.season), m_state.year);
        for (auto& cb : m_dayCallbacks) cb(m_state);
    }
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

const char* TimeSystem::seasonName(int season) {
    static const char* names[] = {"spring", "summer", "autumn", "winter"};
    if (season >= 0 && season < 4) return names[season];
    return "unknown";
}

std::string TimeSystem::formatTime() const {
    int h = static_cast<int>(m_state.hour);
    int m = static_cast<int>((m_state.hour - h) * 60.0f);

    // Capitalize season name for display.
    std::string sn = seasonName(m_state.season);
    if (!sn.empty()) sn[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(sn[0])));

    char buf[64];
    std::snprintf(buf, sizeof(buf), "Day %d, %s, Year %d -- %02d:%02d",
                  m_state.day, sn.c_str(), m_state.year, h, m);
    return buf;
}

// ---------------------------------------------------------------------------
// Day/night tint
// ---------------------------------------------------------------------------

TimeSystem::TintColor TimeSystem::getDayNightTint() const {
    float h = m_state.hour;

    // Full daylight: no tint.
    if (h >= 8.0f && h < 18.0f) {
        return {0, 0, 0, 0};
    }

    // Sunrise: warm orange fading out.
    if (h >= 6.0f && h < 8.0f) {
        float t = (h - 6.0f) / 2.0f; // 0 at 06:00, 1 at 08:00
        auto a = static_cast<uint8_t>((1.0f - t) * 60.0f);
        return {255, 180, 80, a};
    }

    // Sunset: amber fading in.
    if (h >= 18.0f && h < 20.0f) {
        float t = (h - 18.0f) / 2.0f; // 0 at 18:00, 1 at 20:00
        auto a = static_cast<uint8_t>(t * 70.0f);
        return {255, 160, 50, a};
    }

    // Night transitions and deep night.
    // 20:00–22:00: ramp into full darkness.
    if (h >= 20.0f && h < 22.0f) {
        float t = (h - 20.0f) / 2.0f;
        auto a = static_cast<uint8_t>(40.0f + t * 36.0f);
        return {30, 40, 80, a};
    }

    // 04:00–06:00: ramp out of darkness toward sunrise.
    if (h >= 4.0f && h < 6.0f) {
        float t = (h - 4.0f) / 2.0f;
        auto a = static_cast<uint8_t>(76.0f - t * 36.0f);
        return {30, 40, 80, a};
    }

    // Deep night: 22:00–04:00 (wraps through midnight).
    return {30, 40, 80, 76};
}

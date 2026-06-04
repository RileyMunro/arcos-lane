#pragma once

#include <SDL.h>
#include <SDL_ttf.h>

#include "core/SDLWrappers.h"
#include "ecs/Registry.h"

class InputSystem;
class ItemDatabase;

// Renders the 8-slot hotbar at the bottom-center of the screen.
// Handles slot selection via number keys 1-8, mouse scroll, and Q cycle.
//
// All rendering is done at native screen resolution (not logical 380x180)
// so that text is crisp. Coordinates are scaled from logical to native.
class HotbarUI {
public:
    bool init(SDL_Renderer* renderer, const ItemDatabase& itemDb,
              const char* fontPath, int fontSize = 14);

    void update(Registry& reg, const InputSystem& input);
    void render(Registry& reg, SDL_Renderer* renderer);

private:
    static constexpr int SLOTS = 8;

    // Layout in logical coordinates (380x180). Scaled to native at render time.
    static constexpr int L_SLOT  = 18;
    static constexpr int L_PAD   = 1;
    static constexpr int L_TOTAL = SLOTS * L_SLOT + (SLOTS - 1) * L_PAD;
    static constexpr int L_X     = (380 - L_TOTAL) / 2;
    static constexpr int L_Y     = 180 - L_SLOT - 2;

    const ItemDatabase* m_itemDb = nullptr;
    TTFFont m_font;

    void renderText(SDL_Renderer* renderer, const std::string& text,
                    int x, int y, SDL_Color fg = {255, 255, 255, 255});

    static SDL_Color categoryColor(const std::string& itemId, const ItemDatabase& db);
};

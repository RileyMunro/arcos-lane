#pragma once

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

#include "core/SDLWrappers.h"
#include "ecs/Components.h"
#include "ecs/Registry.h"

class InputSystem;
class ItemDatabase;

// Full backpack inventory UI (Tab to open/close).
// Displays a 5x8 grid of slots. Row 0 is the hotbar (shared data).
// Supports click-to-move, drag, right-click split, and hover tooltips.
//
// All rendering is done at native screen resolution for crisp text.
// Input coordinates (mouse) are in logical space (380x180).
class InventoryUI {
public:
    bool init(SDL_Renderer* renderer, const ItemDatabase& itemDb,
              const char* fontPath, int fontSize = 14);

    void update(Registry& reg, const InputSystem& input, float dt);
    void render(Registry& reg, SDL_Renderer* renderer);

    bool isOpen() const { return m_open; }

private:
    bool m_open = false;
    const ItemDatabase* m_itemDb = nullptr;
    TTFFont m_font;
    TTFFont m_titleFont;

    // Drag state.
    int           m_heldFromSlot = -1;
    InventorySlot m_heldItem;

    // Tooltip.
    int   m_hoverSlot = -1;
    float m_hoverTime = 0.0f;

    // Layout in logical coordinates (380x180). Scaled to native at render time.
    static constexpr int SLOT_SIZE = 18;
    static constexpr int SLOT_PAD  = 1;
    static constexpr int GRID_COLS = 8;
    static constexpr int GRID_ROWS = 5;
    static constexpr int GRID_W    = GRID_COLS * SLOT_SIZE + (GRID_COLS - 1) * SLOT_PAD;
    static constexpr int GRID_H    = GRID_ROWS * SLOT_SIZE + (GRID_ROWS - 1) * SLOT_PAD;
    static constexpr int GRID_X    = (380 - GRID_W) / 2;
    static constexpr int GRID_Y    = (180 - GRID_H) / 2;

    // Convert logical mouse position to slot index, or -1.
    int slotAtPos(int mx, int my) const;

    // All render helpers work in native pixel coordinates.
    void renderText(SDL_Renderer* renderer, const std::string& text,
                    int x, int y, SDL_Color fg = {255, 255, 255, 255},
                    TTF_Font* font = nullptr);

    void renderSlot(SDL_Renderer* renderer, const InventorySlot& slot,
                    int x, int y, int size, bool selected);

    void renderTooltip(SDL_Renderer* renderer, const InventorySlot& slot,
                       int nx, int ny, float sx, float sy);
};

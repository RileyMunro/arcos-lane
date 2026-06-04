#pragma once

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

#include "core/SDLWrappers.h"
#include "ecs/Registry.h"

class InputSystem;
class ItemDatabase;
class FermenterSystem;

// Modal fermenter interaction panel. Opened when the player presses E near a fermenter.
// Shows fermenter state (empty / processing / complete) and action buttons.
//
// Follows the same pattern as InventoryUI: native-res rendering, input suppression.
class FermenterUI {
public:
    bool init(SDL_Renderer* renderer, const ItemDatabase& itemDb,
              const char* fontPath, int fontSize = 14);

    void open(Entity fermenterEntity);
    void update(Registry& reg, const InputSystem& input,
                FermenterSystem& fermenter, float dt);
    void render(Registry& reg, SDL_Renderer* renderer);

    bool isOpen() const { return m_open; }

private:
    bool m_open = false;
    Entity m_fermenterEntity = NULL_ENTITY;
    const ItemDatabase* m_itemDb = nullptr;
    TTFFont m_font;
    TTFFont m_titleFont;

    // Panel layout in logical coordinates (380x180).
    static constexpr int PANEL_W = 160;
    static constexpr int PANEL_H = 80;
    static constexpr int PANEL_X = (380 - PANEL_W) / 2;
    static constexpr int PANEL_Y = (180 - PANEL_H) / 2;

    // Button in logical coords (relative to panel).
    static constexpr int BTN_W = 60;
    static constexpr int BTN_H = 14;
    static constexpr int BTN_X = (PANEL_W - BTN_W) / 2;
    static constexpr int BTN_Y = PANEL_H - BTN_H - 8;

    bool isMouseInButton(int mx, int my) const;

    void renderText(SDL_Renderer* renderer, const std::string& text,
                    int x, int y, SDL_Color fg = {255, 255, 255, 255},
                    TTF_Font* font = nullptr);
};

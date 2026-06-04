#include "ui/InventoryUI.h"

#include <spdlog/spdlog.h>

#include "input/InputSystem.h"
#include "world/ItemDatabase.h"

bool InventoryUI::init([[maybe_unused]] SDL_Renderer* renderer,
                        const ItemDatabase& itemDb,
                        const char* fontPath, int fontSize) {
    m_itemDb = &itemDb;

    TTF_Font* raw = TTF_OpenFont(fontPath, fontSize);
    if (!raw) {
        spdlog::error("InventoryUI: failed to load font '{}': {}", fontPath, TTF_GetError());
        return false;
    }
    m_font.reset(raw);

    TTF_Font* titleRaw = TTF_OpenFont(fontPath, fontSize + 4);
    if (titleRaw) {
        m_titleFont.reset(titleRaw);
    }

    spdlog::info("InventoryUI: initialized");
    return true;
}

void InventoryUI::update(Registry& reg, const InputSystem& input, float dt) {
    // Toggle on TAB.
    if (input.isPressed(Action::Inventory)) {
        m_open = !m_open;
        if (!m_open) {
            // Closing: drop held item back.
            if (m_heldFromSlot >= 0) {
                auto view = reg.view<PlayerTag, Inventory>();
                for (auto entity : view) {
                    auto& inv = view.get<Inventory>(entity);
                    auto& slot = inv.slots[m_heldFromSlot];
                    if (slot.itemId.empty()) {
                        slot = m_heldItem;
                    } else if (slot.itemId == m_heldItem.itemId
                               && slot.quality == m_heldItem.quality) {
                        slot.quantity += m_heldItem.quantity;
                    } else {
                        for (auto& s : inv.slots) {
                            if (s.itemId.empty()) {
                                s = m_heldItem;
                                break;
                            }
                        }
                    }
                    break;
                }
                m_heldFromSlot = -1;
                m_heldItem = {};
            }
        }
        return;
    }

    // Close on ESC when open.
    if (m_open && input.isPressed(Action::Cancel)) {
        m_open = false;
        if (m_heldFromSlot >= 0) {
            auto view = reg.view<PlayerTag, Inventory>();
            for (auto entity : view) {
                auto& inv = view.get<Inventory>(entity);
                auto& slot = inv.slots[m_heldFromSlot];
                if (slot.itemId.empty()) {
                    slot = m_heldItem;
                } else {
                    for (auto& s : inv.slots) {
                        if (s.itemId.empty()) { s = m_heldItem; break; }
                    }
                }
                break;
            }
            m_heldFromSlot = -1;
            m_heldItem = {};
        }
        return;
    }

    if (!m_open) return;

    int mx = input.mouseX();
    int my = input.mouseY();
    int hoveredSlot = slotAtPos(mx, my);

    // Tooltip hover tracking.
    if (hoveredSlot != m_hoverSlot) {
        m_hoverSlot = hoveredSlot;
        m_hoverTime = 0.0f;
    } else {
        m_hoverTime += dt;
    }

    // Get player inventory.
    auto view = reg.view<PlayerTag, Inventory>();
    for (auto entity : view) {
        auto& inv = view.get<Inventory>(entity);

        // Left click.
        if (input.mousePressed(MouseButton::Left) && hoveredSlot >= 0) {
            auto& clickedSlot = inv.slots[hoveredSlot];

            if (m_heldItem.itemId.empty()) {
                if (!clickedSlot.itemId.empty()) {
                    m_heldItem = clickedSlot;
                    m_heldFromSlot = hoveredSlot;
                    clickedSlot = {};
                }
            } else {
                if (clickedSlot.itemId.empty()) {
                    clickedSlot = m_heldItem;
                    m_heldItem = {};
                    m_heldFromSlot = -1;
                } else if (clickedSlot.itemId == m_heldItem.itemId
                           && clickedSlot.quality == m_heldItem.quality) {
                    int stackSize = 99;
                    const ItemDefinition* def = m_itemDb->find(clickedSlot.itemId);
                    if (def) stackSize = def->stackSize;

                    int room = stackSize - clickedSlot.quantity;
                    if (room > 0) {
                        int add = (m_heldItem.quantity < room) ? m_heldItem.quantity : room;
                        clickedSlot.quantity += add;
                        m_heldItem.quantity -= add;
                        if (m_heldItem.quantity <= 0) {
                            m_heldItem = {};
                            m_heldFromSlot = -1;
                        }
                    }
                } else {
                    InventorySlot temp = clickedSlot;
                    clickedSlot = m_heldItem;
                    m_heldItem = temp;
                    m_heldFromSlot = hoveredSlot;
                }
            }
        }

        // Right click.
        if (input.mousePressed(MouseButton::Right) && hoveredSlot >= 0) {
            auto& clickedSlot = inv.slots[hoveredSlot];

            if (m_heldItem.itemId.empty()) {
                if (!clickedSlot.itemId.empty() && clickedSlot.quantity > 1) {
                    int half = clickedSlot.quantity / 2;
                    if (half < 1) half = 1;
                    m_heldItem = clickedSlot;
                    m_heldItem.quantity = half;
                    clickedSlot.quantity -= half;
                    m_heldFromSlot = hoveredSlot;
                } else if (!clickedSlot.itemId.empty() && clickedSlot.quantity == 1) {
                    m_heldItem = clickedSlot;
                    m_heldFromSlot = hoveredSlot;
                    clickedSlot = {};
                }
            } else {
                if (clickedSlot.itemId.empty()) {
                    clickedSlot = m_heldItem;
                    clickedSlot.quantity = 1;
                    m_heldItem.quantity -= 1;
                    if (m_heldItem.quantity <= 0) {
                        m_heldItem = {};
                        m_heldFromSlot = -1;
                    }
                } else if (clickedSlot.itemId == m_heldItem.itemId
                           && clickedSlot.quality == m_heldItem.quality) {
                    int stackSize = 99;
                    const ItemDefinition* def = m_itemDb->find(clickedSlot.itemId);
                    if (def) stackSize = def->stackSize;

                    if (clickedSlot.quantity < stackSize) {
                        clickedSlot.quantity += 1;
                        m_heldItem.quantity -= 1;
                        if (m_heldItem.quantity <= 0) {
                            m_heldItem = {};
                            m_heldFromSlot = -1;
                        }
                    }
                }
            }
        }

        break; // only one player
    }
}

void InventoryUI::render(Registry& reg, SDL_Renderer* renderer) {
    if (!m_open) return;

    auto view = reg.view<PlayerTag, Inventory>();
    for (auto entity : view) {
        const auto& inv = view.get<Inventory>(entity);

        // Switch to native resolution for crisp rendering.
        int nativeW = 0, nativeH = 0;
        SDL_GetRendererOutputSize(renderer, &nativeW, &nativeH);
        SDL_RenderSetLogicalSize(renderer, 0, 0);

        float sx = static_cast<float>(nativeW) / 380.0f;
        float sy = static_cast<float>(nativeH) / 180.0f;

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

        // Dark panel background.
        int panelX = static_cast<int>((GRID_X - 6) * sx);
        int panelY = static_cast<int>((GRID_Y - 18) * sy);
        int panelW = static_cast<int>((GRID_W + 12) * sx);
        int panelH = static_cast<int>((GRID_H + 24) * sy);

        SDL_SetRenderDrawColor(renderer, 10, 10, 10, 200);
        SDL_Rect panel = {panelX, panelY, panelW, panelH};
        SDL_RenderFillRect(renderer, &panel);

        SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
        SDL_RenderDrawRect(renderer, &panel);

        // Title.
        renderText(renderer, "Backpack",
                   static_cast<int>(GRID_X * sx),
                   static_cast<int>((GRID_Y - 15) * sy),
                   {200, 200, 200, 255}, m_titleFont.get());

        // Draw 5x8 grid.
        int nSlotSize = static_cast<int>(SLOT_SIZE * sx);
        int nSlotStep = static_cast<int>((SLOT_SIZE + SLOT_PAD) * sx);

        for (int row = 0; row < GRID_ROWS; ++row) {
            for (int col = 0; col < GRID_COLS; ++col) {
                int idx = row * GRID_COLS + col;
                int nx = static_cast<int>(GRID_X * sx) + col * nSlotStep;
                int ny = static_cast<int>(GRID_Y * sy) + row * nSlotStep;
                bool selected = (idx == inv.selectedSlot);
                renderSlot(renderer, inv.slots[idx], nx, ny, nSlotSize, selected);
            }
        }

        // Hotbar label.
        renderText(renderer, "Hotbar",
                   static_cast<int>((GRID_X + GRID_W + 2) * sx),
                   static_cast<int>((GRID_Y + 4) * sy),
                   {120, 120, 120, 200});

        // Held item at cursor (native coords from SDL_GetMouseState).
        if (!m_heldItem.itemId.empty()) {
            int nmx = 0, nmy = 0;
            SDL_GetMouseState(&nmx, &nmy);
            renderSlot(renderer, m_heldItem,
                       nmx - nSlotSize / 2, nmy - nSlotSize / 2,
                       nSlotSize, false);
        }

        // Tooltip.
        if (m_hoverSlot >= 0 && m_hoverTime > 0.3f
            && !inv.slots[m_hoverSlot].itemId.empty()
            && m_heldItem.itemId.empty()) {
            int nmx = 0, nmy = 0;
            SDL_GetMouseState(&nmx, &nmy);
            renderTooltip(renderer, inv.slots[m_hoverSlot],
                          nmx + static_cast<int>(10 * sx),
                          nmy - static_cast<int>(5 * sy),
                          sx, sy);
        }

        // Restore logical resolution.
        SDL_RenderSetLogicalSize(renderer, 380, 180);
        break; // only one player
    }
}

int InventoryUI::slotAtPos(int mx, int my) const {
    if (mx < GRID_X || my < GRID_Y) return -1;

    int col = (mx - GRID_X) / (SLOT_SIZE + SLOT_PAD);
    int row = (my - GRID_Y) / (SLOT_SIZE + SLOT_PAD);

    if (col < 0 || col >= GRID_COLS || row < 0 || row >= GRID_ROWS) return -1;

    int localX = (mx - GRID_X) % (SLOT_SIZE + SLOT_PAD);
    int localY = (my - GRID_Y) % (SLOT_SIZE + SLOT_PAD);
    if (localX >= SLOT_SIZE || localY >= SLOT_SIZE) return -1;

    return row * GRID_COLS + col;
}

void InventoryUI::renderSlot(SDL_Renderer* renderer, const InventorySlot& slot,
                               int x, int y, int size, bool selected) {
    // Background.
    SDL_SetRenderDrawColor(renderer, 30, 30, 30, 200);
    SDL_Rect bg = {x, y, size, size};
    SDL_RenderFillRect(renderer, &bg);

    // Border.
    if (selected) {
        SDL_SetRenderDrawColor(renderer, 255, 215, 0, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 60, 60, 60, 200);
    }
    SDL_RenderDrawRect(renderer, &bg);

    if (slot.itemId.empty() || !m_itemDb) return;

    // Item placeholder (colored rect by category).
    const ItemDefinition* def = m_itemDb->find(slot.itemId);
    SDL_Color col;
    if (def) {
        switch (def->category) {
        case ItemCategory::Crop:    col = { 80, 180,  60, 200}; break;
        case ItemCategory::Seed:    col = {160, 120,  60, 200}; break;
        case ItemCategory::Tool:    col = {140, 140, 150, 200}; break;
        case ItemCategory::Crafted: col = { 80, 120, 200, 200}; break;
        default:                    col = {128, 128, 128, 200}; break;
        }
    } else {
        col = {128, 128, 128, 200};
    }

    int pad = size / 9;
    SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, col.a);
    SDL_Rect itemRect = {x + pad, y + pad, size - pad * 2, size - pad * 2};
    SDL_RenderFillRect(renderer, &itemRect);

    // First letter.
    if (def && !def->name.empty()) {
        std::string letter(1, def->name[0]);
        renderText(renderer, letter, x + pad + 2, y + pad, {255, 255, 255, 255});
    }

    // Quantity badge (bottom-right).
    if (slot.quantity > 1) {
        std::string qty = std::to_string(slot.quantity);
        int tw = 0, th = 0;
        TTF_SizeText(m_font.get(), qty.c_str(), &tw, &th);
        renderText(renderer, qty,
                   x + size - tw - pad,
                   y + size - th - 1,
                   {255, 255, 255, 255});
    }

    // Quality stars (Q1+).
    if (slot.quality > 0) {
        std::string stars(slot.quality, '*');
        int tw = 0, th = 0;
        TTF_SizeText(m_font.get(), stars.c_str(), &tw, &th);
        renderText(renderer, stars, x + pad, y + size - th - 1,
                   {255, 220, 50, 255});
    }
}

void InventoryUI::renderTooltip(SDL_Renderer* renderer, const InventorySlot& slot,
                                  int nx, int ny, float sx, float sy) {
    if (!m_itemDb) return;
    const ItemDefinition* def = m_itemDb->find(slot.itemId);
    if (!def) return;

    // Build tooltip lines.
    std::string name = def->name;
    std::string qualStr;
    if (slot.quality > 0) {
        qualStr = "Quality: " + std::string(slot.quality, '*');
    }
    std::string valueStr;
    if (def->baseValue > 0) {
        int value = static_cast<int>(def->baseValue *
            (slot.quality == 0 ? 1.0f :
             slot.quality == 1 ? 1.25f :
             slot.quality == 2 ? 1.5f : 2.0f));
        valueStr = "Value: " + std::to_string(value) + "cr";
    }

    // Measure text to size the tooltip.
    int lineH = 0;
    TTF_SizeText(m_font.get(), "Ag", nullptr, &lineH);
    lineH += 2;

    int maxTextW = 0;
    int tw = 0;
    TTF_SizeText(m_font.get(), name.c_str(), &tw, nullptr);
    if (tw > maxTextW) maxTextW = tw;
    if (!qualStr.empty()) {
        TTF_SizeText(m_font.get(), qualStr.c_str(), &tw, nullptr);
        if (tw > maxTextW) maxTextW = tw;
    }
    if (!valueStr.empty()) {
        TTF_SizeText(m_font.get(), valueStr.c_str(), &tw, nullptr);
        if (tw > maxTextW) maxTextW = tw;
    }

    int lines = 1;
    if (!qualStr.empty()) lines++;
    if (!valueStr.empty()) lines++;

    int tooltipW = maxTextW + static_cast<int>(6 * sx);
    int tooltipH = lines * lineH + static_cast<int>(4 * sy);

    // Clamp to screen.
    int nativeW = 0, nativeH = 0;
    SDL_GetRendererOutputSize(renderer, &nativeW, &nativeH);
    if (nx + tooltipW > nativeW - 4) nx = nativeW - 4 - tooltipW;
    if (ny + tooltipH > nativeH - 4) ny = nativeH - 4 - tooltipH;
    if (nx < 4) nx = 4;
    if (ny < 4) ny = 4;

    // Background.
    SDL_SetRenderDrawColor(renderer, 15, 15, 25, 230);
    SDL_Rect bg = {nx, ny, tooltipW, tooltipH};
    SDL_RenderFillRect(renderer, &bg);
    SDL_SetRenderDrawColor(renderer, 100, 100, 120, 255);
    SDL_RenderDrawRect(renderer, &bg);

    // Text lines.
    int padX = static_cast<int>(3 * sx);
    int padY = static_cast<int>(2 * sy);
    int ty = ny + padY;

    renderText(renderer, name, nx + padX, ty, {255, 255, 255, 255});
    ty += lineH;
    if (!qualStr.empty()) {
        renderText(renderer, qualStr, nx + padX, ty, {255, 220, 50, 255});
        ty += lineH;
    }
    if (!valueStr.empty()) {
        renderText(renderer, valueStr, nx + padX, ty, {180, 220, 180, 255});
    }
}

void InventoryUI::renderText(SDL_Renderer* renderer, const std::string& text,
                               int x, int y, SDL_Color fg, TTF_Font* font) {
    TTF_Font* f = font ? font : m_font.get();
    if (!f || text.empty()) return;

    SDL_Surface* surface = TTF_RenderText_Blended(f, text.c_str(), fg);
    if (!surface) return;

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        SDL_FreeSurface(surface);
        return;
    }

    SDL_Rect dst = {x, y, surface->w, surface->h};
    SDL_RenderCopy(renderer, texture, nullptr, &dst);

    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}

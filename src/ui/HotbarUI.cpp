#include "ui/HotbarUI.h"

#include <spdlog/spdlog.h>

#include "ecs/Components.h"
#include "input/InputSystem.h"
#include "world/ItemDatabase.h"

bool HotbarUI::init([[maybe_unused]] SDL_Renderer* renderer,
                     const ItemDatabase& itemDb,
                     const char* fontPath, int fontSize) {
    m_itemDb = &itemDb;

    TTF_Font* raw = TTF_OpenFont(fontPath, fontSize);
    if (!raw) {
        spdlog::error("HotbarUI: failed to load font '{}': {}", fontPath, TTF_GetError());
        return false;
    }
    m_font.reset(raw);
    spdlog::info("HotbarUI: font loaded ({}pt)", fontSize);
    return true;
}

void HotbarUI::update(Registry& reg, const InputSystem& input) {
    auto view = reg.view<PlayerTag, Inventory>();
    for (auto entity : view) {
        auto& inv = view.get<Inventory>(entity);

        // Number keys 1-8: direct slot selection.
        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        for (int i = 0; i < SLOTS; ++i) {
            if (keys[SDL_SCANCODE_1 + i]) {
                inv.selectedSlot = i;
            }
        }

        // Mouse scroll wheel: cycle slots.
        int scroll = input.scrollY();
        if (scroll != 0) {
            inv.selectedSlot = ((inv.selectedSlot - scroll) % SLOTS + SLOTS) % SLOTS;
        }

        // Q key (ToolCycle action): increment slot.
        if (input.isPressed(Action::ToolCycle)) {
            inv.selectedSlot = (inv.selectedSlot + 1) % SLOTS;
        }

        break; // only one player
    }
}

void HotbarUI::render(Registry& reg, SDL_Renderer* renderer) {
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

        for (int i = 0; i < SLOTS; ++i) {
            int lx = L_X + i * (L_SLOT + L_PAD);
            int ly = L_Y;

            // Scale to native coords.
            int nx = static_cast<int>(lx * sx);
            int ny = static_cast<int>(ly * sy);
            int nw = static_cast<int>(L_SLOT * sx);
            int nh = static_cast<int>(L_SLOT * sy);

            // Slot background.
            SDL_SetRenderDrawColor(renderer, 20, 20, 20, 180);
            SDL_Rect bg = {nx, ny, nw, nh};
            SDL_RenderFillRect(renderer, &bg);

            // Selected slot border.
            if (i == inv.selectedSlot) {
                SDL_SetRenderDrawColor(renderer, 255, 215, 0, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 80, 80, 80, 200);
            }
            SDL_RenderDrawRect(renderer, &bg);

            // Item placeholder.
            const auto& slot = inv.slots[i];
            if (!slot.itemId.empty() && m_itemDb) {
                SDL_Color col = categoryColor(slot.itemId, *m_itemDb);
                SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, col.a);
                int pad = static_cast<int>(2 * sx);
                SDL_Rect itemRect = {nx + pad, ny + pad, nw - pad * 2, nh - pad * 2};
                SDL_RenderFillRect(renderer, &itemRect);

                // First letter of item name.
                const ItemDefinition* def = m_itemDb->find(slot.itemId);
                if (def && !def->name.empty()) {
                    std::string letter(1, def->name[0]);
                    renderText(renderer, letter,
                               nx + static_cast<int>(3 * sx),
                               ny + static_cast<int>(1 * sy),
                               {255, 255, 255, 255});
                }

                // Bottom-right badge: durability charges (blue) or quantity (white).
                if (slot.durability >= 0) {
                    std::string charges = std::to_string(slot.durability);
                    int tw = 0, th = 0;
                    TTF_SizeText(m_font.get(), charges.c_str(), &tw, &th);
                    renderText(renderer, charges,
                               nx + nw - tw - static_cast<int>(2 * sx),
                               ny + nh - th - static_cast<int>(1 * sy),
                               {100, 180, 255, 255});
                } else if (slot.quantity > 1) {
                    std::string qty = std::to_string(slot.quantity);
                    int tw = 0, th = 0;
                    TTF_SizeText(m_font.get(), qty.c_str(), &tw, &th);
                    renderText(renderer, qty,
                               nx + nw - tw - static_cast<int>(2 * sx),
                               ny + nh - th - static_cast<int>(1 * sy),
                               {255, 255, 255, 255});
                }
            }
        }

        // Restore logical resolution.
        SDL_RenderSetLogicalSize(renderer, 380, 180);
        break; // only one player
    }
}

void HotbarUI::renderText(SDL_Renderer* renderer, const std::string& text,
                            int x, int y, SDL_Color fg) {
    if (!m_font || text.empty()) return;

    SDL_Surface* surface = TTF_RenderText_Blended(m_font.get(), text.c_str(), fg);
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

SDL_Color HotbarUI::categoryColor(const std::string& itemId, const ItemDatabase& db) {
    const ItemDefinition* def = db.find(itemId);
    if (!def) return {128, 128, 128, 200};

    switch (def->category) {
    case ItemCategory::Crop:    return { 80, 180,  60, 200};
    case ItemCategory::Seed:    return {160, 120,  60, 200};
    case ItemCategory::Tool:    return {140, 140, 150, 200};
    case ItemCategory::Crafted: return { 80, 120, 200, 200};
    case ItemCategory::Misc:    return {128, 128, 128, 200};
    }
    return {128, 128, 128, 200};
}

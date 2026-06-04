#include "ui/FermenterUI.h"

#include <spdlog/spdlog.h>

#include "ecs/Components.h"
#include "input/InputSystem.h"
#include "systems/FermenterSystem.h"
#include "systems/InventorySystem.h"
#include "world/ItemDatabase.h"

bool FermenterUI::init([[maybe_unused]] SDL_Renderer* renderer,
                        const ItemDatabase& itemDb,
                        const char* fontPath, int fontSize) {
    m_itemDb = &itemDb;

    TTF_Font* raw = TTF_OpenFont(fontPath, fontSize);
    if (!raw) {
        spdlog::error("FermenterUI: failed to load font '{}': {}", fontPath, TTF_GetError());
        return false;
    }
    m_font.reset(raw);

    TTF_Font* titleRaw = TTF_OpenFont(fontPath, fontSize + 4);
    if (titleRaw) {
        m_titleFont.reset(titleRaw);
    }

    spdlog::info("FermenterUI: initialized");
    return true;
}

void FermenterUI::open(Entity fermenterEntity) {
    m_open = true;
    m_fermenterEntity = fermenterEntity;
}

void FermenterUI::update(Registry& reg, const InputSystem& input,
                          FermenterSystem& fermenter, [[maybe_unused]] float dt) {
    if (!m_open) return;

    // Close on ESC or E.
    if (input.isPressed(Action::Cancel) || input.isPressed(Action::Interact)) {
        m_open = false;
        m_fermenterEntity = NULL_ENTITY;
        return;
    }

    if (!reg.valid(m_fermenterEntity)) {
        m_open = false;
        return;
    }

    const auto& fd = reg.get<FermenterData>(m_fermenterEntity);

    // Handle button click.
    if (input.mousePressed(MouseButton::Left)) {
        int mx = input.mouseX();
        int my = input.mouseY();

        if (isMouseInButton(mx, my)) {
            // Find player entity.
            Entity player = NULL_ENTITY;
            auto view = reg.view<PlayerTag>();
            for (auto e : view) { player = e; break; }

            if (player == NULL_ENTITY) return;

            if (fd.inputItemId.empty()) {
                // Empty state: try to start fermentation.
                fermenter.tryStart(reg, m_fermenterEntity, player);
            } else if (fd.complete) {
                // Complete state: collect output.
                fermenter.tryCollect(reg, m_fermenterEntity, player);
            }
        }
    }
}

void FermenterUI::render(Registry& reg, SDL_Renderer* renderer) {
    if (!m_open) return;
    if (!reg.valid(m_fermenterEntity)) return;

    const auto& fd = reg.get<FermenterData>(m_fermenterEntity);

    // Switch to native resolution for crisp rendering.
    int nativeW = 0, nativeH = 0;
    SDL_GetRendererOutputSize(renderer, &nativeW, &nativeH);
    SDL_RenderSetLogicalSize(renderer, 0, 0);

    float sx = static_cast<float>(nativeW) / 380.0f;
    float sy = static_cast<float>(nativeH) / 180.0f;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    // Panel background.
    int px = static_cast<int>(PANEL_X * sx);
    int py = static_cast<int>(PANEL_Y * sy);
    int pw = static_cast<int>(PANEL_W * sx);
    int ph = static_cast<int>(PANEL_H * sy);

    SDL_SetRenderDrawColor(renderer, 10, 10, 10, 220);
    SDL_Rect panel = {px, py, pw, ph};
    SDL_RenderFillRect(renderer, &panel);

    SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
    SDL_RenderDrawRect(renderer, &panel);

    // Title.
    renderText(renderer, "Fermenter",
               px + static_cast<int>(6 * sx),
               py + static_cast<int>(4 * sy),
               {200, 200, 200, 255}, m_titleFont.get());

    int textY = py + static_cast<int>(22 * sy);
    int textX = px + static_cast<int>(6 * sx);

    if (fd.inputItemId.empty()) {
        // Empty state.
        renderText(renderer, "Status: Empty", textX, textY, {160, 160, 160, 255});
        textY += static_cast<int>(12 * sy);
        renderText(renderer, "Requires: 5x Glowwheat", textX, textY, {180, 180, 140, 255});

        // Check if player has enough glowwheat.
        Entity player = NULL_ENTITY;
        auto view = reg.view<PlayerTag>();
        for (auto e : view) { player = e; break; }

        bool canStart = player != NULL_ENTITY
            && InventorySystem::hasItem(reg, player, "glowwheat", 5);

        // Start button.
        int bx = px + static_cast<int>(BTN_X * sx);
        int by = py + static_cast<int>(BTN_Y * sy);
        int bw = static_cast<int>(BTN_W * sx);
        int bh = static_cast<int>(BTN_H * sy);

        if (canStart) {
            SDL_SetRenderDrawColor(renderer, 40, 100, 50, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 50, 50, 50, 200);
        }
        SDL_Rect btn = {bx, by, bw, bh};
        SDL_RenderFillRect(renderer, &btn);
        SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
        SDL_RenderDrawRect(renderer, &btn);

        SDL_Color textColor = canStart ? SDL_Color{255, 255, 255, 255}
                                       : SDL_Color{100, 100, 100, 255};
        renderText(renderer, "Start", bx + static_cast<int>(14 * sx),
                   by + static_cast<int>(1 * sy), textColor);

    } else if (!fd.complete) {
        // Processing state.
        renderText(renderer, "Fermenting...", textX, textY, {180, 160, 80, 255});
        textY += static_cast<int>(12 * sy);

        std::string daysStr = std::to_string(fd.daysRemaining) + " day"
                              + (fd.daysRemaining != 1 ? "s" : "") + " remaining";
        renderText(renderer, daysStr, textX, textY, {160, 160, 160, 255});

        textY += static_cast<int>(12 * sy);
        std::string inputStr = std::to_string(fd.inputQuantity) + "x Glowwheat";
        renderText(renderer, inputStr, textX, textY, {140, 140, 140, 200});

    } else {
        // Complete state.
        renderText(renderer, "Complete!", textX, textY, {80, 200, 80, 255});
        textY += static_cast<int>(12 * sy);
        renderText(renderer, "Output: 1x Glowbrew", textX, textY, {80, 120, 200, 255});

        // Collect button.
        int bx = px + static_cast<int>(BTN_X * sx);
        int by = py + static_cast<int>(BTN_Y * sy);
        int bw = static_cast<int>(BTN_W * sx);
        int bh = static_cast<int>(BTN_H * sy);

        SDL_SetRenderDrawColor(renderer, 40, 80, 120, 255);
        SDL_Rect btn = {bx, by, bw, bh};
        SDL_RenderFillRect(renderer, &btn);
        SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
        SDL_RenderDrawRect(renderer, &btn);

        renderText(renderer, "Collect", bx + static_cast<int>(8 * sx),
                   by + static_cast<int>(1 * sy), {255, 255, 255, 255});
    }

    // Restore logical resolution.
    SDL_RenderSetLogicalSize(renderer, 380, 180);
}

bool FermenterUI::isMouseInButton(int mx, int my) const {
    int bx = PANEL_X + BTN_X;
    int by = PANEL_Y + BTN_Y;
    return mx >= bx && mx < bx + BTN_W && my >= by && my < by + BTN_H;
}

void FermenterUI::renderText(SDL_Renderer* renderer, const std::string& text,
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

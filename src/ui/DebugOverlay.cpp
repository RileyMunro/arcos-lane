#include "ui/DebugOverlay.h"

#include <spdlog/spdlog.h>

bool DebugOverlay::init([[maybe_unused]] SDL_Renderer* renderer,
                        const char* fontPath, int fontSize) {
    TTF_Font* raw = TTF_OpenFont(fontPath, fontSize);
    if (!raw) {
        spdlog::error("Failed to load debug font '{}': {}", fontPath, TTF_GetError());
        return false;
    }
    m_font.reset(raw);
    spdlog::info("Debug overlay font loaded ({}pt)", fontSize);
    return true;
}

void DebugOverlay::pushLine(std::string line) {
    m_lines.push_back(std::move(line));
}

void DebugOverlay::render(SDL_Renderer* renderer) {
    if (!m_font || m_lines.empty()) {
        m_lines.clear();
        return;
    }

    constexpr int padX = 8;
    constexpr int padY = 8;
    int y = padY;

    for (const auto& line : m_lines) {
        y += renderText(renderer, line, padX, y);
    }

    m_lines.clear();
}

int DebugOverlay::renderText(SDL_Renderer* renderer, const std::string& text,
                             int x, int y, SDL_Color fg) {
    if (text.empty()) return 0;

    SDL_Surface* surface = TTF_RenderText_Blended(m_font.get(), text.c_str(), fg);
    if (!surface) return 0;

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        SDL_FreeSurface(surface);
        return 0;
    }

    SDL_Rect dst = { x, y, surface->w, surface->h };
    SDL_RenderCopy(renderer, texture, nullptr, &dst);

    int height = surface->h;
    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
    return height;
}

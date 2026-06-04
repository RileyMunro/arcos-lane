#pragma once

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>
#include <vector>

#include "core/SDLWrappers.h"

// On-screen debug text overlay, toggled with F1.
//
// Usage each frame:
//   1. Any system calls pushLine("label: value") to queue text
//   2. GameLoop calls render() which draws all queued lines and clears the buffer
//
// Text is rendered at native screen resolution (not logical resolution)
// so the caller must disable SDL_RenderSetLogicalSize before calling render().
//
// Designed for future extension into a dev console: pushLine() is the stable
// interface that won't change when scroll history and text input are added.
class DebugOverlay {
public:
    // Load font from disk. Call once after TTF_Init.
    // fontSize is in native screen pixels (not logical pixels).
    bool init(SDL_Renderer* renderer, const char* fontPath, int fontSize = 14);

    void toggle() { m_visible = !m_visible; }
    bool isVisible() const { return m_visible; }

    // Queue a line of text for this frame. Cleared after render().
    void pushLine(std::string line);

    // Draw all queued lines at native resolution, then clear the buffer.
    // Caller is responsible for disabling SDL_RenderSetLogicalSize before this.
    void render(SDL_Renderer* renderer);

private:
    TTFFont                  m_font;
    bool                     m_visible = false;
    std::vector<std::string> m_lines;

    // Draw one line of text at (x,y) in native screen coords.
    // Returns the height of the rendered line (for stacking).
    int renderText(SDL_Renderer* renderer, const std::string& text,
                   int x, int y, SDL_Color fg = {200, 255, 200, 255});
};

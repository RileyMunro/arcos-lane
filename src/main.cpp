#include <SDL.h>
#include <spdlog/spdlog.h>

#include "core/SDLWrappers.h"
#include "core/GameLoop.h"
#include "utils/Logger.h"

static constexpr int         WINDOW_WIDTH  = 1280;
static constexpr int         WINDOW_HEIGHT = 720;
static constexpr int         VIRTUAL_WIDTH  = 380;
static constexpr int         VIRTUAL_HEIGHT = 180;
static constexpr const char* WINDOW_TITLE  = "Farmgame";

int main(int /*argc*/, char* /*argv*/[]) {
    Logger::init();
    spdlog::info("=== Farmgame starting ===");

    // SDL_Init is guarded by SDLContext; SDL_Quit runs on scope exit.
    SDLContext sdl{SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER};
    if (!sdl.ok()) {
        spdlog::error("SDL_Init failed: {}", sdl.error());
        return 1;
    }

    SDLWindow window{
        SDL_CreateWindow(
            WINDOW_TITLE,
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            WINDOW_WIDTH, WINDOW_HEIGHT,
            SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
        )
    };
    if (!window) {
        spdlog::error("SDL_CreateWindow failed: {}", SDL_GetError());
        return 1;
    }

    SDLRenderer renderer{
        SDL_CreateRenderer(
            window.get(), -1,
            SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
        )
    };
    if (!renderer) {
        spdlog::error("SDL_CreateRenderer failed: {}", SDL_GetError());
        return 1;
    }

    // Logical resolution independent of window size (scales up on hi-DPI).
    SDL_RenderSetLogicalSize(renderer.get(), VIRTUAL_WIDTH, VIRTUAL_HEIGHT);

    spdlog::info("Window ready: {}x{}", WINDOW_WIDTH, WINDOW_HEIGHT);

    GameLoop loop;
    loop.run(window.get(), renderer.get());

    spdlog::info("=== Farmgame shutdown ===");
    return 0;
}

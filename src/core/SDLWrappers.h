#pragma once

#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <memory>

// RAII deleters for SDL resource types.
// Never call SDL_DestroyX manually in game logic — use these wrappers.

struct SDLWindowDeleter   { void operator()(SDL_Window*   p) const { SDL_DestroyWindow(p);   } };
struct SDLRendererDeleter { void operator()(SDL_Renderer* p) const { SDL_DestroyRenderer(p); } };
struct SDLTextureDeleter  { void operator()(SDL_Texture*  p) const { SDL_DestroyTexture(p);  } };
struct SDLSurfaceDeleter  { void operator()(SDL_Surface*  p) const { SDL_FreeSurface(p);     } };
struct TTFFontDeleter     { void operator()(TTF_Font*     p) const { TTF_CloseFont(p);      } };

using SDLWindow   = std::unique_ptr<SDL_Window,   SDLWindowDeleter>;
using SDLRenderer = std::unique_ptr<SDL_Renderer, SDLRendererDeleter>;
using SDLTexture  = std::unique_ptr<SDL_Texture,  SDLTextureDeleter>;
using SDLSurface  = std::unique_ptr<SDL_Surface,  SDLSurfaceDeleter>;
using TTFFont     = std::unique_ptr<TTF_Font,     TTFFontDeleter>;

// SDL subsystem RAII guard.
// Calls SDL_Quit on destruction, ensuring cleanup even on early return.
class SDLContext {
public:
    explicit SDLContext(Uint32 flags) : m_ok(SDL_Init(flags) == 0) {}
    ~SDLContext() { if (m_ok) SDL_Quit(); }

    SDLContext(const SDLContext&)            = delete;
    SDLContext& operator=(const SDLContext&) = delete;

    bool ok()    const { return m_ok; }
    const char* error() const { return SDL_GetError(); }

private:
    bool m_ok;
};

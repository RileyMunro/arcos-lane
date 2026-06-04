#include "systems/RenderSystem.h"

#include <algorithm>
#include <vector>

#include "ecs/Components.h"

void RenderSystem::update(Registry& registry,
                          SDL_Renderer* renderer,
                          float cameraX,
                          float cameraY)
{
    // Collect draw calls so we can sort before submitting to SDL.
    struct DrawCall {
        float            screenX;
        float            screenY;
        SDL_Rect         srcRect;
        SDL_Texture*     texture;
        int              layer;
        float            sortY; // world Y, used for within-layer ordering
        SDL_RendererFlip flip;
    };

    std::vector<DrawCall> drawCalls;
    drawCalls.reserve(64);

    auto view = registry.view<Transform, Sprite>();
    view.each([&](const Transform& tf, const Sprite& sp) {
        if (!sp.texture) return;

        drawCalls.push_back({
            tf.x - cameraX,
            tf.y - cameraY,
            sp.srcRect,
            sp.texture,
            sp.layer,
            tf.y,
            sp.flip
        });
    });

    // Sort: layer ascending, then Y ascending (painter's algorithm).
    std::sort(drawCalls.begin(), drawCalls.end(),
        [](const DrawCall& a, const DrawCall& b) {
            if (a.layer != b.layer) return a.layer < b.layer;
            return a.sortY < b.sortY;
        });

    for (const auto& dc : drawCalls) {
        SDL_Rect dst = {
            static_cast<int>(dc.screenX),
            static_cast<int>(dc.screenY),
            dc.srcRect.w,
            dc.srcRect.h
        };
        SDL_RenderCopyEx(renderer, dc.texture, &dc.srcRect, &dst,
                         0.0, nullptr, dc.flip);
    }
}

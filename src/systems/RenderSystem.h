#pragma once

#include <SDL.h>
#include "ecs/Registry.h"

// Queries all entities with Transform + Sprite, sorts them by draw order,
// and renders them to the screen.
//
// Draw order: layer ascending first, then Y position ascending within a layer.
// This gives correct painter's-algorithm depth for top-down games — entities
// lower on screen appear in front of entities higher on screen.
//
// cameraX/cameraY are the world-space position of the top-left corner of the
// viewport. Subtracted from each entity's world position before drawing.
// Defaults to (0, 0) until the CameraSystem is implemented in task 1.6.
class RenderSystem {
public:
    void update(Registry& registry,
                SDL_Renderer* renderer,
                float cameraX = 0.0f,
                float cameraY = 0.0f);
};

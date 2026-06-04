#include "systems/CollisionSystem.h"

#include "ecs/Components.h"

// Returns true if the AABB (world-space) overlaps any solid tile.
static bool overlaps_solid(float left, float top, float right, float bottom,
                           const TileMap& tileMap) {
    int tw = tileMap.tileWidth();
    int th = tileMap.tileHeight();

    int startCol = static_cast<int>(left)              / tw;
    int endCol   = static_cast<int>(right  - 0.01f)    / tw;
    int startRow = static_cast<int>(top)               / th;
    int endRow   = static_cast<int>(bottom - 0.01f)    / th;

    for (int r = startRow; r <= endRow; ++r)
        for (int c = startCol; c <= endCol; ++c)
            if (tileMap.isSolid(c, r)) return true;

    return false;
}

void CollisionSystem::update(Registry& registry, const TileMap& tileMap,
                             float dt) {
    auto view = registry.view<Transform, Velocity, Collider>();
    view.each([&](Transform& tf, const Velocity& vel, const Collider& col) {
        if (!col.solid) return;

        // Previous position (before MovementSystem applied velocity).
        float prevX = tf.x - vel.dx * vel.speed * dt;
        float prevY = tf.y - vel.dy * vel.speed * dt;

        // --- Resolve X axis ---
        float tryX = tf.x;
        float left   = tryX + col.rect.x;
        float top    = prevY + col.rect.y;
        float right  = left + col.rect.w;
        float bottom = top  + col.rect.h;

        if (overlaps_solid(left, top, right, bottom, tileMap))
            tryX = prevX;

        // --- Resolve Y axis (using resolved X) ---
        float tryY = tf.y;
        left   = tryX + col.rect.x;
        top    = tryY + col.rect.y;
        right  = left + col.rect.w;
        bottom = top  + col.rect.h;

        if (overlaps_solid(left, top, right, bottom, tileMap))
            tryY = prevY;

        tf.x = tryX;
        tf.y = tryY;
    });
}

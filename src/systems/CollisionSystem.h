#pragma once

#include "ecs/Registry.h"
#include "world/TileMap.h"

// Resolves entity-vs-tilemap collision after MovementSystem has moved entities.
//
// For every entity with Transform + Velocity + Collider:
//   1. Compute previous position by undoing velocity * dt
//   2. Try X axis alone — revert if any overlapped tile is solid
//   3. Try Y axis (with resolved X) — revert if any overlapped tile is solid
//   4. Result: wall sliding (axes resolved independently)
class CollisionSystem {
public:
    void update(Registry& registry, const TileMap& tileMap, float dt);
};

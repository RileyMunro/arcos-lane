#pragma once

#include "ecs/Registry.h"

// Applies velocity to position each fixed tick.
//
// For every entity with Transform + Velocity:
//   transform.x += velocity.dx * velocity.speed * dt
//   transform.y += velocity.dy * velocity.speed * dt
//
// This system does NOT handle collision. The InputSystem sets dx/dy;
// MovementSystem moves the entity; collision resolution (task 1.5)
// will either prevent the move or push the entity back out.
class MovementSystem {
public:
    void update(Registry& registry, float dt);
};

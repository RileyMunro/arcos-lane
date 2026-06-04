#pragma once

#include "ecs/Registry.h"

// Advances animation frame timers and updates Sprite srcRect.
//
// For every entity with Animation + AnimationState + Sprite:
//   1. Accumulate dt into elapsed timer
//   2. When elapsed >= frameDuration, advance frameIndex (wrapping)
//   3. Set Sprite::srcRect to the current frame's rect
//   4. If entity has Facing component and facing Right, set Sprite::flip
class AnimationSystem {
public:
    void update(Registry& registry, float dt);
};

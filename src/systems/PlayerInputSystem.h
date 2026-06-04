#pragma once

#include "ecs/Registry.h"

class InputSystem;

// Reads InputSystem state and writes Velocity + Facing on PlayerTag entities.
// Does NOT touch AnimationState — that is AnimationSystem's responsibility.
class PlayerInputSystem {
public:
    void update(Registry& registry, const InputSystem& input);
};

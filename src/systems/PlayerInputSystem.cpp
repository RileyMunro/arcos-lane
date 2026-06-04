#include "systems/PlayerInputSystem.h"

#include "ecs/Components.h"
#include "input/InputSystem.h"

void PlayerInputSystem::update(Registry& registry, const InputSystem& input) {
    auto view = registry.view<PlayerTag, Velocity, Facing>();
    view.each([&](Velocity& vel, Facing& facing) {
        float dx = 0.0f, dy = 0.0f;

        if (input.isHeld(Action::MoveUp))    dy -= 1.0f;
        if (input.isHeld(Action::MoveDown))  dy += 1.0f;
        if (input.isHeld(Action::MoveLeft))  dx -= 1.0f;
        if (input.isHeld(Action::MoveRight)) dx += 1.0f;

        // Normalize diagonal so it doesn't move faster.
        if (dx != 0.0f && dy != 0.0f) {
            constexpr float INV_SQRT2 = 0.7071067811865475f;
            dx *= INV_SQRT2;
            dy *= INV_SQRT2;
        }

        vel.dx = dx;
        vel.dy = dy;

        // Update facing only when moving (preserve last direction when idle).
        if (dx != 0.0f || dy != 0.0f) {
            if (dy < 0.0f)       facing.dir = Direction::Up;
            else if (dy > 0.0f)  facing.dir = Direction::Down;
            else if (dx < 0.0f)  facing.dir = Direction::Left;
            else if (dx > 0.0f)  facing.dir = Direction::Right;
        }
    });
}

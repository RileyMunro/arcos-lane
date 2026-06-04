#pragma once

#include "ecs/Registry.h"

// Updates camera position each tick: smooth follow → clamp to map bounds → apply shake.
// Runs after Animation, before Render in the update order.
//
// The Camera component stores the viewport position, target entity, map bounds,
// and shake state. CameraSystem writes renderX/renderY each frame, which the
// render pass reads to offset all drawing.
class CameraSystem {
public:
    void update(Registry& registry, float dt);

    // Trigger a screen shake effect on all cameras.
    static void shake(Registry& registry, float intensity, float duration);
};

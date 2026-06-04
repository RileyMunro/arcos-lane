#pragma once

#include "ecs/Registry.h"

class TileMap;

// Resolves the nearest Interactable entity to the player's facing position.
// Pure query — no behavior. Systems dispatch by Interactable::type after calling findNearest().
//
// Also responsible for spawning ECS entities from named map objects (bed, water_source)
// so they participate in the generic interaction system.
class InteractSystem {
public:
    // Spawn Interactable entities for known map objects (bed_sleep, water_source).
    void init(Registry& registry, const TileMap& tileMap);

    // Returns the closest Interactable entity within its radius of the player's
    // facing target position, or entt::null if nothing is in range.
    Entity findNearest(Registry& registry, Entity player) const;
};

#include "systems/InteractSystem.h"

#include <spdlog/spdlog.h>

#include "ecs/Components.h"
#include "world/TileMap.h"

void InteractSystem::init(Registry& registry, const TileMap& tileMap) {
    // Spawn Interactable entities for known map objects.
    struct MapInteractable {
        const char* objectName;
        const char* type;
        float       radius;
    };

    static constexpr MapInteractable MAP_INTERACTABLES[] = {
        {"bed_sleep",    "bed",          20.0f},
        {"water_source", "water_source", 20.0f},
    };

    for (const auto& mi : MAP_INTERACTABLES) {
        const MapObject* obj = tileMap.findObject(mi.objectName);
        if (!obj) {
            spdlog::warn("InteractSystem: '{}' not found in map — skipped", mi.objectName);
            continue;
        }

        Entity e = registry.create();
        registry.emplace<Transform>(e,
                                     obj->x + obj->width / 2.0f,
                                     obj->y + obj->height / 2.0f);
        registry.emplace<Interactable>(e, mi.radius, std::string(mi.type));

        spdlog::info("InteractSystem: spawned '{}' interactable at ({}, {})",
                     mi.type, obj->x, obj->y);
    }
}

Entity InteractSystem::findNearest(Registry& registry, Entity player) const {
    if (!registry.valid(player)) return NULL_ENTITY;

    const auto& tf   = registry.get<Transform>(player);
    const auto& face = registry.get<Facing>(player);

    // Compute the position the player is facing (center + 16px in facing dir).
    float targetX = tf.x + 8.0f;
    float targetY = tf.y + 8.0f;
    switch (face.dir) {
    case Direction::Up:    targetY -= 16.0f; break;
    case Direction::Down:  targetY += 16.0f; break;
    case Direction::Left:  targetX -= 16.0f; break;
    case Direction::Right: targetX += 16.0f; break;
    }

    Entity closest = NULL_ENTITY;
    float closestDistSq = 1e12f;

    auto view = registry.view<Transform, Interactable>();
    for (auto entity : view) {
        const auto& itf = view.get<Transform>(entity);
        const auto& ia  = view.get<Interactable>(entity);

        float dx = targetX - itf.x;
        float dy = targetY - itf.y;
        float distSq = dx * dx + dy * dy;

        if (distSq < ia.radius * ia.radius && distSq < closestDistSq) {
            closestDistSq = distSq;
            closest = entity;
        }
    }

    return closest;
}

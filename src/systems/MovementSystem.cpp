#include "systems/MovementSystem.h"

#include "ecs/Components.h"

void MovementSystem::update(Registry& registry, float dt) {
    auto view = registry.view<Transform, Velocity>();
    view.each([dt](Transform& tf, const Velocity& vel) {
        tf.x += vel.dx * vel.speed * dt;
        tf.y += vel.dy * vel.speed * dt;
    });
}

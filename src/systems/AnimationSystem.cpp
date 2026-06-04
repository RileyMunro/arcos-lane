#include "systems/AnimationSystem.h"

#include <entt/entt.hpp>

#include "ecs/Components.h"

void AnimationSystem::update(Registry& registry, float dt) {
    auto view = registry.view<Animation, AnimationState, Sprite>();
    view.each([&](entt::entity entity, const Animation& anim,
                  AnimationState& state, Sprite& sprite) {
        // Derive animation name from Velocity + Facing if present.
        if (registry.all_of<Velocity, Facing>(entity)) {
            const auto& vel    = registry.get<Velocity>(entity);
            const auto& facing = registry.get<Facing>(entity);

            bool moving = (vel.dx != 0.0f || vel.dy != 0.0f);
            const char* prefix = moving ? "walk_" : "idle_";
            const char* dirStr = "down";
            switch (facing.dir) {
                case Direction::Down:  dirStr = "down";  break;
                case Direction::Left:  dirStr = "left";  break;
                case Direction::Up:    dirStr = "up";    break;
                case Direction::Right: dirStr = "right"; break;
            }
            std::string newAnim = std::string(prefix) + dirStr;

            if (state.currentAnim != newAnim) {
                state.currentAnim = newAnim;
                state.frameIndex  = 0;
                state.elapsed     = 0.0f;
            }
        }

        auto it = anim.animations.find(state.currentAnim);
        if (it == anim.animations.end() || it->second.frames.empty()) return;

        const AnimationDef& def = it->second;

        state.elapsed += dt;
        while (state.elapsed >= def.frameDuration) {
            state.elapsed -= def.frameDuration;
            state.frameIndex = (state.frameIndex + 1)
                               % static_cast<int>(def.frames.size());
        }

        sprite.srcRect = def.frames[state.frameIndex];

        if (registry.all_of<Facing>(entity)) {
            const auto& facing = registry.get<Facing>(entity);
            sprite.flip = (facing.dir == Direction::Right)
                          ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        }
    });
}

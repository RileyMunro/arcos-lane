#include "systems/CameraSystem.h"

#include "ecs/Components.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

void CameraSystem::update(Registry& registry, float dt) {
    auto cameraView = registry.view<Camera>();

    for (auto entity : cameraView) {
        auto& cam = cameraView.get<Camera>(entity);

        // 1. Determine where the camera wants to be (centered on target).
        float targetX = cam.x;
        float targetY = cam.y;

        if (cam.target != entt::null && registry.valid(cam.target)) {
            const auto* tf = registry.try_get<Transform>(cam.target);
            if (tf) {
                // Center viewport on target sprite center (+8 = half of 16px).
                targetX = tf->x + 8.0f - cam.viewportW / 2.0f;
                targetY = tf->y + 8.0f - cam.viewportH / 2.0f;
            }
        }

        // 2. Smooth exponential follow (1 - e^(-speed*dt) approximation).
        //    Higher speed = snappier follow. 8.0 feels responsive but not jarring.
        constexpr float followSpeed = 8.0f;
        float t = 1.0f - std::exp(-followSpeed * dt);
        cam.x += (targetX - cam.x) * t;
        cam.y += (targetY - cam.y) * t;

        // 3. Clamp to map boundaries so the camera never shows past the edges.
        float maxX = cam.mapW - cam.viewportW;
        float maxY = cam.mapH - cam.viewportH;

        if (maxX < 0.0f) {
            cam.x = maxX / 2.0f; // map smaller than viewport: center it
        } else {
            cam.x = std::clamp(cam.x, 0.0f, maxX);
        }

        if (maxY < 0.0f) {
            cam.y = maxY / 2.0f;
        } else {
            cam.y = std::clamp(cam.y, 0.0f, maxY);
        }

        // 4. Apply screen shake offset.
        float shakeOffX = 0.0f;
        float shakeOffY = 0.0f;

        if (cam.shakeDuration > 0.0f) {
            cam.shakeDuration -= dt;

            // Random jitter within [-intensity, +intensity].
            shakeOffX = ((std::rand() / static_cast<float>(RAND_MAX)) * 2.0f - 1.0f)
                        * cam.shakeIntensity;
            shakeOffY = ((std::rand() / static_cast<float>(RAND_MAX)) * 2.0f - 1.0f)
                        * cam.shakeIntensity;

            // Linear decay of intensity over time.
            cam.shakeIntensity -= cam.shakeDecay * dt;
            if (cam.shakeIntensity < 0.0f)
                cam.shakeIntensity = 0.0f;

            if (cam.shakeDuration <= 0.0f) {
                cam.shakeDuration  = 0.0f;
                cam.shakeIntensity = 0.0f;
            }
        }

        // 5. Write final render position.
        cam.renderX = cam.x + shakeOffX;
        cam.renderY = cam.y + shakeOffY;
    }
}

void CameraSystem::shake(Registry& registry, float intensity, float duration) {
    auto view = registry.view<Camera>();
    for (auto entity : view) {
        auto& cam = view.get<Camera>(entity);
        cam.shakeIntensity = intensity;
        cam.shakeDuration  = duration;
        // Decay rate so intensity reaches ~0 by end of duration.
        cam.shakeDecay = (duration > 0.0f) ? (intensity / duration) : intensity;
    }
}

#pragma once
#include <cmath>
#include <algorithm>
#include "../graphics/math3d.h"

class FirstPersonController {
public:
    Vec3 position = Vec3(0.0f, 1.7f, 8.0f);
    float yaw = 0.0f;
    float pitch = 0.0f;
    float moveX = 0.0f;
    float moveY = 0.0f;
    float moveSpeed = 4.6f;

    // Calibrated for 720x1600 design-pixel deltas (a full-width 720px swipe rotates ~2.3 rad / ~132 deg)
    float lookSensitivity = 0.0032f;

    Vec3 forward() const {
        float cp = std::cos(pitch);
        return Vec3(
            std::sin(yaw) * cp,
            std::sin(pitch),
            -std::cos(yaw) * cp
        ).normalized();
    }

    Vec3 right() const {
        return Vec3(
            std::cos(yaw),
            0.0f,
            std::sin(yaw)
        ).normalized();
    }

    Vec3 up() const {
        return cross3(right(), forward()).normalized();
    }

    Vec3 eye() const {
        return position;
    }

    Vec3 target() const {
        return position + forward();
    }

    // dx, dy are in 720x1600 design space units (independent of FPS)
    void rotateByPixels(float dx, float dy) {
        yaw += dx * lookSensitivity;
        pitch -= dy * lookSensitivity;

        const float twoPi = 6.28318530718f;
        if (yaw > twoPi) yaw -= twoPi;
        if (yaw < -twoPi) yaw += twoPi;

        const float pitchLimit = 1.48f; // ~85 degrees prevents gimbal/camera flip
        pitch = clampf(pitch, -pitchLimit, pitchLimit);
    }

    void setMovement(float x, float y) {
        moveX = clampf(x, -1.0f, 1.0f);
        moveY = clampf(y, -1.0f, 1.0f);
    }

    void update(float dt) {
        Vec3 f(std::sin(yaw), 0.0f, -std::cos(yaw));
        Vec3 r(std::cos(yaw), 0.0f, std::sin(yaw));
        Vec3 velocity = r * moveX + f * moveY;

        float len = std::sqrt(velocity.x * velocity.x + velocity.z * velocity.z);
        if (len > 1.0f) {
            velocity = velocity * (1.0f / len);
        }

        position = position + velocity * (moveSpeed * dt);

        // Keep player within ground bounds
        position.x = clampf(position.x, -48.0f, 48.0f);
        position.z = clampf(position.z, -48.0f, 48.0f);
        position.y = 1.7f;
    }
};

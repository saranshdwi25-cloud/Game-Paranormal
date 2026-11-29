#pragma once
#include <algorithm>
#include "../graphics/math3d.h"

class AdaptiveResolutionController {
private:
    bool enabled = false;
    float dynamicScaleMultiplier = 1.0f;
    float minMultiplier = 0.72f;
    float maxMultiplier = 1.00f;
    float cooldownTimer = 0.0f;
    float sustainedOverBudgetTimer = 0.0f;
    float sustainedUnderBudgetTimer = 0.0f;
    float targetFrameBudgetMs = 18.5f; // ~54+ FPS sustained target

public:
    void setEnabled(bool isEnabled) {
        enabled = isEnabled;
        if (!enabled) {
            dynamicScaleMultiplier = 1.0f;
            sustainedOverBudgetTimer = 0.0f;
            sustainedUnderBudgetTimer = 0.0f;
        }
    }

    bool isEnabled() const { return enabled; }
    float getScaleMultiplier() const { return enabled ? dynamicScaleMultiplier : 1.0f; }

    // Returns true if internal 3D render target scale changed
    bool update(float dt, float measuredFrameMs, bool isPaused) {
        if (!enabled || isPaused || dt <= 0.0f) return false;

        if (cooldownTimer > 0.0f) {
            cooldownTimer = std::max(0.0f, cooldownTimer - dt);
            return false;
        }

        if (measuredFrameMs > targetFrameBudgetMs * 1.15f) {
            sustainedOverBudgetTimer += dt;
            sustainedUnderBudgetTimer = 0.0f;
            if (sustainedOverBudgetTimer >= 1.25f && dynamicScaleMultiplier > minMultiplier + 0.01f) {
                dynamicScaleMultiplier = std::max(minMultiplier, dynamicScaleMultiplier - 0.05f);
                sustainedOverBudgetTimer = 0.0f;
                cooldownTimer = 2.0f;
                return true;
            }
        } else if (measuredFrameMs < targetFrameBudgetMs * 0.78f) {
            sustainedUnderBudgetTimer += dt;
            sustainedOverBudgetTimer = 0.0f;
            if (sustainedUnderBudgetTimer >= 2.50f && dynamicScaleMultiplier < maxMultiplier - 0.01f) {
                dynamicScaleMultiplier = std::min(maxMultiplier, dynamicScaleMultiplier + 0.05f);
                sustainedUnderBudgetTimer = 0.0f;
                cooldownTimer = 2.5f;
                return true;
            }
        } else {
            sustainedOverBudgetTimer = std::max(0.0f, sustainedOverBudgetTimer - dt * 0.5f);
            sustainedUnderBudgetTimer = std::max(0.0f, sustainedUnderBudgetTimer - dt * 0.5f);
        }

        return false;
    }
};

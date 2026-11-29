#pragma once
#include <cmath>
#include <algorithm>
#include "../../graphics/math3d.h"

enum class GhostStrengthProfile {
    Weak = 0,
    Medium = 1,
    Powerful = 2
};

// Clean interface for any paranormal electromagnetic source (test emitter today, AI ghost entity later).
class IParanormalSignalProvider {
public:
    virtual ~IParanormalSignalProvider() {}

    virtual bool isSignalActive() const = 0;
    virtual Vec3 getSourcePosition() const = 0;
    virtual float getGhostPower() const = 0;
    virtual float getDetectionRadius() const = 0;
    virtual float sampleSignalStrengthAt(const Vec3& probePos) const = 0;
    virtual float getSignalFluctuationAt(const Vec3& probePos, float timeSeconds) const = 0;
};

// Configurable paranormal signal source separating detection range from ghost intensity.
class ParanormalSignalSource : public IParanormalSignalProvider {
public:
    Vec3 position = Vec3(0.0f, 1.2f, 2.2f);
    bool enabled = true;

    // Separated range & intensity parameters
    float ghostPower = 0.78f;         // 0.0 - 1.0 normalized paranormal strength
    float detectionRadius = 17.5f;    // Outer detection boundary in world units (15-20m)
    float innerRadius = 2.0f;         // Core peak zone radius
    float maxFieldStrength = 4.95f;   // Peak milligauss output at innerRadius
    float signalStability = 0.78f;    // 0.0 (erratic) to 1.0 (very steady)
    float pulseIntensity = 0.14f;     // Low-frequency paranormal surge amplitude

    float pulsePhase = 0.0f;

    void configureProfile(GhostStrengthProfile profile) {
        switch (profile) {
            case GhostStrengthProfile::Weak:
                // Smaller range, mostly Green (L1-L2), occasional Yellow (L3) up close
                ghostPower = 0.42f;
                detectionRadius = 11.5f;
                innerRadius = 1.4f;
                maxFieldStrength = 2.45f;
                signalStability = 0.86f;
                pulseIntensity = 0.10f;
                break;

            case GhostStrengthProfile::Medium:
                // Moderate range, Green + Yellow (L1-L3), occasional Orange (L4) up close
                ghostPower = 0.68f;
                detectionRadius = 15.5f;
                innerRadius = 1.8f;
                maxFieldStrength = 3.65f;
                signalStability = 0.76f;
                pulseIntensity = 0.14f;
                break;

            case GhostStrengthProfile::Powerful:
                // Large range (18m), climbs smoothly from Green -> Yellow -> Orange -> Red (L5)
                ghostPower = 0.94f;
                detectionRadius = 18.5f;
                innerRadius = 2.2f;
                maxFieldStrength = 5.00f;
                signalStability = 0.64f;
                pulseIntensity = 0.18f;
                break;
        }
    }

    void update(float dt) {
        if (dt <= 0.0f) return;
        float rate = 1.05f + 0.55f * (1.0f - clampf(signalStability, 0.0f, 1.0f));
        pulsePhase += dt * rate;
        if (pulsePhase > 6.28318530718f) {
            pulsePhase -= 6.28318530718f;
        }
    }

    bool isSignalActive() const override {
        return enabled && detectionRadius > 0.05f && maxFieldStrength > 0.01f;
    }

    Vec3 getSourcePosition() const override {
        return position;
    }

    float getGhostPower() const override {
        return ghostPower;
    }

    float getDetectionRadius() const override {
        return detectionRadius;
    }

    float sampleSignalStrengthAt(const Vec3& probePos) const override {
        if (!isSignalActive()) return 0.0f;

        Vec3 delta = position - probePos;
        float dist = delta.length();
        if (dist >= detectionRadius) return 0.0f;

        float span = std::max(detectionRadius - innerRadius, 0.01f);
        // normalizedDist: 1.0 inside innerRadius -> 0.0 at detectionRadius
        float u = 1.0f - clampf((dist - innerRadius) / span, 0.0f, 1.0f);

        // Smooth progressive curve:
        // - Zero derivative at u = 0 (no abrupt jump when entering detectionRadius)
        // - Gentle exponent (1.35) instead of harsh quadratic (2.0) so early detection begins at 15-18m
        float smoothEntry = u * u * (3.0f - 2.0f * u);
        float progressiveCurve = std::pow(u, 1.35f);
        float falloff = 0.45f * smoothEntry + 0.55f * progressiveCurve;

        float peak = maxFieldStrength * clampf(0.35f + 0.65f * ghostPower, 0.1f, 1.25f);
        float wave = 1.0f + pulseIntensity * std::sin(pulsePhase) * u;

        return clampf(peak * falloff * wave, 0.0f, 5.2f);
    }

    float getSignalFluctuationAt(const Vec3& probePos, float timeSeconds) const override {
        if (!isSignalActive()) return 0.0f;

        Vec3 delta = position - probePos;
        float dist = delta.length();
        if (dist >= detectionRadius) return 0.0f;

        float proximity = 1.0f - clampf(dist / detectionRadius, 0.0f, 1.0f);
        float instability = 1.0f - clampf(signalStability, 0.0f, 1.0f);
        float amp = (0.04f + 0.18f * instability * ghostPower) * proximity;

        float wave =
            0.55f * std::sin(timeSeconds * 4.7f + pulsePhase) +
            0.30f * std::cos(timeSeconds * 9.3f) +
            0.15f * std::sin(timeSeconds * 17.9f);
        return amp * wave;
    }
};

// Backwards-compatible alias for existing references
using EMFTestFieldSource = ParanormalSignalSource;

// Pure sensor logic decoupled from rendering.
class EMFSensor {
private:
    float externalFieldStrength = 0.0f;
    float externalFluctuation = 0.0f;
    float rawReading = 0.12f;
    float smoothedReading = 0.12f;
    float noiseTime = 0.0f;

    int currentLevel = 0;
    float levelHoldTimer = 0.0f;
    float ledBrightness[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

    static int computeLevelWithHysteresis(float reading, int prevLevel) {
        // Calibrated thresholds with 0.14 mG hysteresis band to eliminate level chatter
        const float upThresholds[5]   = {0.42f, 1.28f, 2.22f, 3.18f, 4.10f};
        const float downThresholds[5] = {0.28f, 1.14f, 2.08f, 3.04f, 3.96f};

        int lvl = prevLevel;
        while (lvl < 5 && reading >= upThresholds[lvl]) {
            ++lvl;
        }
        while (lvl > 0 && reading < downThresholds[lvl - 1]) {
            --lvl;
        }
        return lvl;
    }

public:
    void reset() {
        externalFieldStrength = 0.0f;
        externalFluctuation = 0.0f;
        rawReading = 0.12f;
        smoothedReading = 0.12f;
        noiseTime = 0.0f;
        currentLevel = 0;
        levelHoldTimer = 0.0f;
        for (int i = 0; i < 5; ++i) {
            ledBrightness[i] = 0.0f;
        }
    }

    void setFieldStrength(float strength, float fluctuation = 0.0f) {
        externalFieldStrength = clampf(strength, 0.0f, 5.5f);
        externalFluctuation = clampf(fluctuation, -0.6f, 0.6f);
    }

    float getFieldStrength() const {
        return externalFieldStrength;
    }

    void sampleFromProvider(const IParanormalSignalProvider* provider, const Vec3& probePos) {
        if (!provider || !provider->isSignalActive()) {
            setFieldStrength(0.0f, 0.0f);
            return;
        }
        float strength = provider->sampleSignalStrengthAt(probePos);
        float fluct = provider->getSignalFluctuationAt(probePos, noiseTime);
        setFieldStrength(strength, fluct);
    }

    void update(float dt) {
        if (dt <= 0.0f) return;
        noiseTime += dt;

        // Subtle ambient baseline drift when idle + source-driven fluctuation when active
        float ambientJitter =
            0.025f * std::sin(noiseTime * 4.8f) +
            0.015f * std::cos(noiseTime * 10.9f);

        float baseline = 0.14f;
        float targetRaw = clampf(baseline + externalFieldStrength + externalFluctuation + ambientJitter, 0.0f, 5.0f);
        rawReading = targetRaw;

        // Smooth exponential damping (responsive climb, natural decay)
        float responseRate = (targetRaw > smoothedReading) ? 7.2f : 4.6f;
        float alpha = 1.0f - std::exp(-responseRate * dt);
        smoothedReading += (targetRaw - smoothedReading) * alpha;

        levelHoldTimer += dt;
        int candidateLevel = computeLevelWithHysteresis(smoothedReading, currentLevel);
        if (candidateLevel != currentLevel && levelHoldTimer >= 0.09f) {
            currentLevel = candidateLevel;
            levelHoldTimer = 0.0f;
        }

        for (int i = 0; i < 5; ++i) {
            float targetGlow = 0.0f;
            if (currentLevel >= (i + 1)) {
                float levelBoost = 0.78f + 0.22f * clampf((smoothedReading - static_cast<float>(i)) / 1.2f, 0.0f, 1.0f);
                targetGlow = clampf(levelBoost, 0.0f, 1.0f);
            }

            float ledSpeed = (targetGlow > ledBrightness[i]) ? 16.0f : 9.0f;
            float ledAlpha = 1.0f - std::exp(-ledSpeed * dt);
            ledBrightness[i] += (targetGlow - ledBrightness[i]) * ledAlpha;
            if (ledBrightness[i] < 0.005f) ledBrightness[i] = 0.0f;
        }
    }

    float getReading() const {
        return smoothedReading;
    }

    float getRawReading() const {
        return rawReading;
    }

    int getLevel() const {
        return currentLevel;
    }

    float getLedBrightness(int index) const {
        if (index < 0 || index >= 5) return 0.0f;
        return ledBrightness[index];
    }

    const char* getStatusText() const {
        switch (currentLevel) {
            case 0:  return "IDLE";
            case 1:  return "WEAK";
            case 2:  return "LOW";
            case 3:  return "MODERATE";
            case 4:  return "STRONG";
            case 5:  return "CRITICAL";
            default: return "IDLE";
        }
    }
};

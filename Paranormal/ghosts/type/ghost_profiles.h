#pragma once
#include "../../graphics/math3d.h"
#include "ghost_type.h"

namespace paranormal {

// Tunable data-driven configuration for any ghost archetype + normalized power [0.0..1.0].
struct GhostProfile {
    GhostType type = GhostType::Residual;
    bool hasEMFLevel5Evidence = false;
    bool hasDOTSProjectorEvidence = false;
    float ghostPower = 0.5f;             // Normalized [0.0 .. 1.0]

    // EMF characteristics (tuned to shorter, room-focused detection ranges)
    float baseEmfIntensity = 2.2f;       // Baseline active milligauss output at innerRadius
    float maxEmfSpikeIntensity = 3.5f;   // Peak milligauss during an EMF spike/surge
    float emfDetectionRadius = 11.0f;    // Outer EMF detection radius (meters)
    float emfInnerRadius = 1.6f;         // Core peak zone radius (meters)
    float emfActivityFrequency = 0.25f;  // Base probability/sec of minor fluctuations
    float emfSpikeProbability = 0.15f;   // Base probability of triggering a discrete EMF spike during Active/Surge
    float signalStability = 0.80f;       // 0.0 = erratic, 1.0 = steady

    // Temperature & cold-spot characteristics
    float baseTemperatureOffsetC = -6.0f;   // Ambient anomaly offset during Passive/Active (Celsius)
    float surgeTemperatureOffsetC = -10.0f; // Peak temperature drop during Active/Surge (Celsius)
    float coldSpotRadius = 3.2f;            // Spatial cold-spot radius (meters)
    float coldSpotFalloffPower = 1.45f;     // Smooth gradient exponent
    float coldSpotDuration = 12.0f;         // Base duration of cold anomaly intensification (seconds)

    // Activity scheduler timings (seconds)
    float dormantMinSec = 10.0f;
    float dormantMaxSec = 20.0f;
    float passiveMinSec = 8.0f;
    float passiveMaxSec = 15.0f;
    float activeMinSec = 6.0f;
    float activeMaxSec = 12.0f;
    float surgeMinSec = 3.0f;
    float surgeMaxSec = 6.0f;
    float cooldownMinSec = 5.0f;
    float cooldownMaxSec = 10.0f;

    // State transition weights (0.0 .. 1.0)
    float surgeChanceFromActive = 0.35f;
};

struct GhostTuningTable {
    static float lerpParam(float weakVal, float strongVal, float power) {
        float p = clampf(power, 0.0f, 1.0f);
        return weakVal + (strongVal - weakVal) * p;
    }
};

} // namespace paranormal

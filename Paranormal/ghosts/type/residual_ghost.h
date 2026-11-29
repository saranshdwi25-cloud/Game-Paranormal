#pragma once
#include "ghost_profiles.h"

namespace paranormal {

// TYPE A — RESIDUAL
// Weak, lingering imprint. Mostly passive/dormant, subtle temperature drops,
// narrow weak cold spots, rare moderate EMF spikes. Requires careful investigation.
class ResidualGhostArchetype {
public:
    static GhostProfile buildProfile(float rawPower) {
        float p = clampf(rawPower, 0.0f, 1.0f);
        GhostProfile cfg;
        cfg.type = GhostType::Residual;
        cfg.ghostPower = p;

        cfg.baseEmfIntensity      = GhostTuningTable::lerpParam(1.35f, 2.55f, p);
        cfg.maxEmfSpikeIntensity  = GhostTuningTable::lerpParam(2.15f, 3.65f, p);
        cfg.emfDetectionRadius    = GhostTuningTable::lerpParam(9.0f,  12.2f, p);
        cfg.emfInnerRadius        = GhostTuningTable::lerpParam(1.25f, 1.65f, p);
        cfg.emfActivityFrequency  = GhostTuningTable::lerpParam(0.10f, 0.24f, p);
        cfg.emfSpikeProbability   = GhostTuningTable::lerpParam(0.08f, 0.24f, p);
        cfg.signalStability       = GhostTuningTable::lerpParam(0.90f, 0.78f, p);

        cfg.baseTemperatureOffsetC  = GhostTuningTable::lerpParam(-3.2f, -6.4f, p);
        cfg.surgeTemperatureOffsetC = GhostTuningTable::lerpParam(-5.5f, -9.8f, p);
        cfg.coldSpotRadius          = GhostTuningTable::lerpParam(2.1f,  3.1f,  p);
        cfg.coldSpotFalloffPower    = 1.65f;
        cfg.coldSpotDuration        = GhostTuningTable::lerpParam(7.0f,  12.0f, p);

        cfg.dormantMinSec  = GhostTuningTable::lerpParam(16.0f, 10.0f, p);
        cfg.dormantMaxSec  = GhostTuningTable::lerpParam(26.0f, 17.0f, p);
        cfg.passiveMinSec  = GhostTuningTable::lerpParam(12.0f,  9.0f, p);
        cfg.passiveMaxSec  = GhostTuningTable::lerpParam(20.0f, 14.0f, p);
        cfg.activeMinSec   = GhostTuningTable::lerpParam(5.0f,   8.0f, p);
        cfg.activeMaxSec   = GhostTuningTable::lerpParam(9.0f,  13.0f, p);
        cfg.surgeMinSec    = GhostTuningTable::lerpParam(2.0f,   3.5f, p);
        cfg.surgeMaxSec    = GhostTuningTable::lerpParam(3.5f,   5.5f, p);
        cfg.cooldownMinSec = 7.0f;
        cfg.cooldownMaxSec = 12.0f;

        cfg.surgeChanceFromActive = GhostTuningTable::lerpParam(0.15f, 0.32f, p);
        return cfg;
    }
};

} // namespace paranormal

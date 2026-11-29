#pragma once
#include "ghost_profiles.h"

namespace paranormal {

// TYPE B — POLTERGEIST
// Volatile, high-energy entity. Strong electromagnetic disturbances, frequent bursts,
// sharp EMF spikes, low signal stability, and moderate activity-linked cold bursts.
class PoltergeistArchetype {
public:
    static GhostProfile buildProfile(float rawPower) {
        float p = clampf(rawPower, 0.0f, 1.0f);
        GhostProfile cfg;
        cfg.type = GhostType::Poltergeist;
        cfg.hasEMFLevel5Evidence = true;
        cfg.ghostPower = p;

        cfg.baseEmfIntensity      = GhostTuningTable::lerpParam(2.45f, 3.75f, p);
        cfg.maxEmfSpikeIntensity  = GhostTuningTable::lerpParam(4.45f, 5.00f, p);
        cfg.emfDetectionRadius    = GhostTuningTable::lerpParam(10.5f, 14.5f, p);
        cfg.emfInnerRadius        = GhostTuningTable::lerpParam(1.50f, 2.10f, p);
        cfg.emfActivityFrequency  = GhostTuningTable::lerpParam(0.38f, 0.72f, p);
        cfg.emfSpikeProbability   = GhostTuningTable::lerpParam(0.42f, 0.78f, p);
        cfg.signalStability       = GhostTuningTable::lerpParam(0.48f, 0.24f, p);

        cfg.baseTemperatureOffsetC  = GhostTuningTable::lerpParam(-4.2f, -7.8f, p);
        cfg.surgeTemperatureOffsetC = GhostTuningTable::lerpParam(-7.2f, -11.8f, p);
        cfg.coldSpotRadius          = GhostTuningTable::lerpParam(2.5f,  3.6f,  p);
        cfg.coldSpotFalloffPower    = 1.45f;
        cfg.coldSpotDuration        = GhostTuningTable::lerpParam(6.0f,  10.5f, p);

        cfg.dormantMinSec  = GhostTuningTable::lerpParam(7.0f,  4.0f,  p);
        cfg.dormantMaxSec  = GhostTuningTable::lerpParam(13.0f, 8.0f,  p);
        cfg.passiveMinSec  = GhostTuningTable::lerpParam(6.0f,  4.0f,  p);
        cfg.passiveMaxSec  = GhostTuningTable::lerpParam(11.0f, 7.5f,  p);
        cfg.activeMinSec   = GhostTuningTable::lerpParam(7.0f,  10.0f, p);
        cfg.activeMaxSec   = GhostTuningTable::lerpParam(12.0f, 16.0f, p);
        cfg.surgeMinSec    = GhostTuningTable::lerpParam(3.5f,  5.5f,  p);
        cfg.surgeMaxSec    = GhostTuningTable::lerpParam(6.0f,  8.5f,  p);
        cfg.cooldownMinSec = 4.0f;
        cfg.cooldownMaxSec = 7.5f;

        cfg.surgeChanceFromActive = GhostTuningTable::lerpParam(0.48f, 0.76f, p);
        return cfg;
    }
};

} // namespace paranormal

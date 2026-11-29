#pragma once
#include "ghost_profiles.h"

namespace paranormal {

// TYPE C — WRAITH
// Frigid atmospheric anomaly. Severe localized temperature drops, wide cold-spot radius,
// prolonged cold periods, and moderate EMF with rare sharp spikes.
class WraithArchetype {
public:
    static GhostProfile buildProfile(float rawPower) {
        float p = clampf(rawPower, 0.0f, 1.0f);
        GhostProfile cfg;
        cfg.type = GhostType::Wraith;
        cfg.hasEMFLevel5Evidence = true;
        cfg.ghostPower = p;

        cfg.baseEmfIntensity      = GhostTuningTable::lerpParam(1.80f, 2.85f, p);
        cfg.maxEmfSpikeIntensity  = GhostTuningTable::lerpParam(4.45f, 4.75f, p);
        cfg.emfDetectionRadius    = GhostTuningTable::lerpParam(9.5f,  13.2f, p);
        cfg.emfInnerRadius        = GhostTuningTable::lerpParam(1.40f, 1.85f, p);
        cfg.emfActivityFrequency  = GhostTuningTable::lerpParam(0.18f, 0.36f, p);
        cfg.emfSpikeProbability   = GhostTuningTable::lerpParam(0.16f, 0.35f, p);
        cfg.signalStability       = GhostTuningTable::lerpParam(0.74f, 0.56f, p);

        // Primary signature: deep freezing temperature drops & large cold-spot radius
        cfg.baseTemperatureOffsetC  = GhostTuningTable::lerpParam(-11.2f, -17.5f, p);
        cfg.surgeTemperatureOffsetC = GhostTuningTable::lerpParam(-15.0f, -23.5f, p);
        cfg.coldSpotRadius          = GhostTuningTable::lerpParam(3.8f,   5.4f,   p);
        cfg.coldSpotFalloffPower    = 1.25f;
        cfg.coldSpotDuration        = GhostTuningTable::lerpParam(14.0f,  24.0f,  p);

        cfg.dormantMinSec  = GhostTuningTable::lerpParam(11.0f, 6.0f,  p);
        cfg.dormantMaxSec  = GhostTuningTable::lerpParam(18.0f, 11.0f, p);
        cfg.passiveMinSec  = GhostTuningTable::lerpParam(10.0f, 8.0f,  p);
        cfg.passiveMaxSec  = GhostTuningTable::lerpParam(16.0f, 13.0f, p);
        cfg.activeMinSec   = GhostTuningTable::lerpParam(8.0f,  12.0f, p);
        cfg.activeMaxSec   = GhostTuningTable::lerpParam(14.0f, 19.0f, p);
        cfg.surgeMinSec    = GhostTuningTable::lerpParam(3.0f,  4.5f,  p);
        cfg.surgeMaxSec    = GhostTuningTable::lerpParam(5.0f,  7.5f,  p);
        cfg.cooldownMinSec = 5.0f;
        cfg.cooldownMaxSec = 9.0f;

        cfg.surgeChanceFromActive = GhostTuningTable::lerpParam(0.28f, 0.50f, p);
        return cfg;
    }
};

} // namespace paranormal

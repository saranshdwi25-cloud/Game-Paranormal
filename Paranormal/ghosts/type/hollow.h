#pragma once
#include "ghost_profiles.h"
namespace paranormal {
struct HollowArchetype {
    static GhostProfile buildProfile(float power) {
        GhostProfile p;
        p.type = GhostType::Hollow;
        p.hasEMFLevel5Evidence = false;
        p.hasDOTSProjectorEvidence = true;
        p.ghostPower = clampf(power, 0.0f, 1.0f);
        p.baseEmfIntensity = 2.1f;
        p.maxEmfSpikeIntensity = 2.9f;
        p.emfDetectionRadius = 8.5f;
        p.emfInnerRadius = 1.6f;
        p.emfActivityFrequency = 0.10f;
        p.emfSpikeProbability = 0.08f;
        p.signalStability = 0.88f;
        p.baseTemperatureOffsetC = -3.0f;
        p.surgeTemperatureOffsetC = -6.0f;
        p.coldSpotRadius = 2.5f;
        p.coldSpotFalloffPower = 0.90f;
        p.dormantMinSec = 18.0f; p.dormantMaxSec = 30.0f;
        p.passiveMinSec = 10.0f; p.passiveMaxSec = 18.0f;
        p.activeMinSec = 4.0f; p.activeMaxSec = 8.0f;
        p.surgeMinSec = 2.0f; p.surgeMaxSec = 3.0f;
        p.cooldownMinSec = 6.0f; p.cooldownMaxSec = 12.0f;
        return p;
    }
};
} // namespace paranormal

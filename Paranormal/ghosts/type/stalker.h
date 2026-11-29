#pragma once
#include "ghost_profiles.h"
namespace paranormal {
struct StalkerArchetype {
    static GhostProfile buildProfile(float power) {
        GhostProfile p;
        p.type = GhostType::Stalker;
        p.hasEMFLevel5Evidence = true;
        p.hasDOTSProjectorEvidence = false;
        p.ghostPower = clampf(power, 0.0f, 1.0f);
        p.baseEmfIntensity = 2.4f;
        p.maxEmfSpikeIntensity = 3.8f;
        p.emfDetectionRadius = 12.0f;
        p.emfInnerRadius = 1.7f;
        p.emfActivityFrequency = 0.22f;
        p.emfSpikeProbability = 0.17f;
        p.signalStability = 0.66f;
        p.baseTemperatureOffsetC = -5.0f;
        p.surgeTemperatureOffsetC = -8.0f;
        p.coldSpotRadius = 3.0f;
        p.coldSpotFalloffPower = 1.35f;
        p.dormantMinSec = 6.0f; p.dormantMaxSec = 12.0f;
        p.passiveMinSec = 5.0f; p.passiveMaxSec = 9.0f;
        p.activeMinSec = 9.0f; p.activeMaxSec = 16.0f;
        p.surgeMinSec = 4.0f; p.surgeMaxSec = 7.0f;
        p.cooldownMinSec = 6.0f; p.cooldownMaxSec = 12.0f;
        return p;
    }
};
} // namespace paranormal

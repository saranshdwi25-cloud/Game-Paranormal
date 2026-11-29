#pragma once
#include "ghost_profiles.h"
namespace paranormal {
struct MimicArchetype {
    static GhostProfile buildProfile(float power) {
        GhostProfile p;
        p.type = GhostType::Mimic;
        p.hasEMFLevel5Evidence = false;
        p.hasDOTSProjectorEvidence = false;
        p.ghostPower = clampf(power, 0.0f, 1.0f);
        p.baseEmfIntensity = 2.5f;
        p.maxEmfSpikeIntensity = 3.9f;
        p.emfDetectionRadius = 11.0f;
        p.emfInnerRadius = 1.6f;
        p.emfActivityFrequency = 0.24f;
        p.emfSpikeProbability = 0.18f;
        p.signalStability = 0.72f;
        p.baseTemperatureOffsetC = -4.0f;
        p.surgeTemperatureOffsetC = -8.0f;
        p.coldSpotRadius = 3.0f;
        p.coldSpotFalloffPower = 1.4f;
        p.dormantMinSec = 10.0f; p.dormantMaxSec = 18.0f;
        p.passiveMinSec = 7.0f; p.passiveMaxSec = 13.0f;
        p.activeMinSec = 6.0f; p.activeMaxSec = 12.0f;
        p.surgeMinSec = 3.0f; p.surgeMaxSec = 6.0f;
        p.cooldownMinSec = 6.0f; p.cooldownMaxSec = 12.0f;
        return p;
    }
};
} // namespace paranormal

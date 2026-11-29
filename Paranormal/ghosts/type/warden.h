#pragma once
#include "ghost_profiles.h"
namespace paranormal {
struct WardenArchetype {
    static GhostProfile buildProfile(float power) {
        GhostProfile p;
        p.type = GhostType::Warden;
        p.hasEMFLevel5Evidence = true;
        p.hasDOTSProjectorEvidence = true;
        p.ghostPower = clampf(power, 0.0f, 1.0f);
        p.baseEmfIntensity = 2.6f;
        p.maxEmfSpikeIntensity = 3.7f;
        p.emfDetectionRadius = 10.0f;
        p.emfInnerRadius = 1.8f;
        p.emfActivityFrequency = 0.20f;
        p.emfSpikeProbability = 0.16f;
        p.signalStability = 0.84f;
        p.baseTemperatureOffsetC = -5.0f;
        p.surgeTemperatureOffsetC = -9.0f;
        p.coldSpotRadius = 3.4f;
        p.coldSpotFalloffPower = 1.5f;
        p.dormantMinSec = 12.0f; p.dormantMaxSec = 20.0f;
        p.passiveMinSec = 8.0f; p.passiveMaxSec = 14.0f;
        p.activeMinSec = 7.0f; p.activeMaxSec = 12.0f;
        p.surgeMinSec = 3.0f; p.surgeMaxSec = 5.0f;
        p.cooldownMinSec = 6.0f; p.cooldownMaxSec = 12.0f;
        return p;
    }
};
} // namespace paranormal

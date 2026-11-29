#pragma once
#include <cmath>
#include <random>
#include <algorithm>
#include "../../graphics/math3d.h"
#include "../../hunting_gadgets/emf_metre/emf_sensor.h"
#include "../type/ghost_type.h"
#include "../type/ghost_profiles.h"

namespace paranormal {

struct EMFSpikeEvent {
    bool active = false;
    float elapsed = 0.0f;
    float attackSec = 0.25f;
    float holdSec = 0.65f;
    float decaySec = 1.10f;
    float peakBonusMg = 0.0f;

    float totalDuration() const { return attackSec + holdSec + decaySec; }

    float evaluateEnvelope() const {
        if (!active) return 0.0f;
        if (elapsed < attackSec) {
            float t = elapsed / std::max(attackSec, 0.001f);
            return peakBonusMg * (t * t * (3.0f - 2.0f * t));
        }
        float afterAttack = elapsed - attackSec;
        if (afterAttack < holdSec) return peakBonusMg;
        float afterHold = afterAttack - holdSec;
        if (afterHold < decaySec) {
            float t = 1.0f - (afterHold / std::max(decaySec, 0.001f));
            return peakBonusMg * (t * t);
        }
        return 0.0f;
    }
};

class GhostEMFActivity : public IParanormalSignalProvider {
private:
    GhostProfile profile;
    Vec3 sourcePosition = Vec3(0.0f, 1.37f, 0.0f);
    Vec3 interactionPosition = Vec3(0.0f, 1.37f, 0.0f);
    bool active = false;

    float currentEffectiveIntensity = 0.0f;
    float targetStateIntensity = 0.0f;
    float pulsePhase = 0.0f;
    float spikeCooldownTimer = 0.0f;
    EMFSpikeEvent activeSpike;

    float computeStateTargetIntensity(GhostActivityState state) const {
        switch (state) {
            case GhostActivityState::Dormant:
                return profile.baseEmfIntensity * ((profile.type == GhostType::Residual) ? 0.14f : 0.28f);
            case GhostActivityState::Passive:
                return profile.baseEmfIntensity * 0.58f;
            case GhostActivityState::Active:
                return profile.baseEmfIntensity * 1.00f;
            case GhostActivityState::Surge:
                return clampf(profile.baseEmfIntensity * 1.18f, 0.0f, profile.maxEmfSpikeIntensity * 0.92f);
            case GhostActivityState::Cooldown:
                return profile.baseEmfIntensity * 0.36f;
            default:
                return profile.baseEmfIntensity * 0.5f;
        }
    }

    void startSpike(GhostActivityState state, std::mt19937& rng, const Vec3* eventPosition = nullptr) {
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        float powerScale = 0.95f + 0.05f * profile.ghostPower;
        float stateScale = (state == GhostActivityState::Surge) ? 1.0f : 0.78f;

        activeSpike.active = true;
        activeSpike.elapsed = 0.0f;
        interactionPosition = eventPosition ? *eventPosition : sourcePosition;
        const float desiredPeak = profile.hasEMFLevel5Evidence ? 4.28f : 3.82f;
        // Evidence capability is explicit per archetype. Non-EMF5 ghosts stay
        // below the calibrated 4.10 mG threshold even when they produce spikes.
        const float targetPeak = std::min(profile.maxEmfSpikeIntensity, desiredPeak);
        activeSpike.peakBonusMg = std::max(0.0f, targetPeak - currentEffectiveIntensity) * powerScale * stateScale;
        if (profile.hasEMFLevel5Evidence)
            activeSpike.peakBonusMg = std::max(activeSpike.peakBonusMg, std::max(0.0f, 4.28f - currentEffectiveIntensity));

        if (profile.type == GhostType::Poltergeist) {
            activeSpike.attackSec = 0.20f + 0.18f * unit(rng);
            activeSpike.holdSec   = 2.2f + 1.2f * unit(rng);
            activeSpike.decaySec  = 2.0f + 1.5f * unit(rng);
            spikeCooldownTimer    = 1.6f + 2.2f * (1.0f - profile.ghostPower);
        } else if (profile.type == GhostType::Wraith) {
            activeSpike.attackSec = 0.22f + 0.18f * unit(rng);
            activeSpike.holdSec   = 2.8f + 1.4f * unit(rng);
            activeSpike.decaySec  = 2.4f + 1.8f * unit(rng);
            spikeCooldownTimer    = 3.4f + 3.2f * (1.0f - profile.ghostPower);
        } else {
            activeSpike.attackSec = 0.24f + 0.20f * unit(rng);
            activeSpike.holdSec   = 2.0f + 1.0f * unit(rng);
            activeSpike.decaySec  = 2.2f + 1.6f * unit(rng);
            spikeCooldownTimer    = 4.5f + 4.0f * (1.0f - profile.ghostPower);
        }
    }

public:
    void initialize(const GhostProfile& cfg, const Vec3& spawnPos) {
        profile = cfg;
        sourcePosition = spawnPos;
        active = true;
        pulsePhase = 0.0f;
        spikeCooldownTimer = 1.5f;
        activeSpike = EMFSpikeEvent{};

        targetStateIntensity = computeStateTargetIntensity(GhostActivityState::Passive);
        currentEffectiveIntensity = targetStateIntensity;
    }

    void setSourcePosition(const Vec3& pos) { sourcePosition = pos; }

    // Kept as a source-compatible no-op: interactions are no longer restricted
    // to the investigation's initial favourite room.
    void setFavouriteRoomBounds(float, float, float, float) {}
    void triggerImmediateSpike(GhostActivityState state, std::mt19937& rng) { startSpike(state, rng); }
    void triggerSpikeAt(GhostActivityState state, std::mt19937& rng, const Vec3& position) {
        // Entry-triggered clue: pin this event to the player's position inside the Favourite Room.
        startSpike(state, rng, &position);
    }

    void update(float dt, GhostActivityState state, bool stateJustChanged, std::mt19937& rng) {
        if (!active || dt <= 0.0f) return;

        targetStateIntensity = computeStateTargetIntensity(state);
        float rate = (targetStateIntensity > currentEffectiveIntensity) ? 2.4f : 1.15f;
        float alpha = 1.0f - std::exp(-rate * dt);
        currentEffectiveIntensity += (targetStateIntensity - currentEffectiveIntensity) * alpha;

        float instability = 1.0f - clampf(profile.signalStability, 0.0f, 1.0f);
        pulsePhase += dt * (1.1f + 1.8f * instability) * (0.75f + profile.emfActivityFrequency);
        if (pulsePhase > 6.28318530718f) pulsePhase -= 6.28318530718f;

        if (activeSpike.active) {
            activeSpike.elapsed += dt;
            if (activeSpike.elapsed >= activeSpike.totalDuration()) {
                activeSpike.active = false;
                activeSpike.elapsed = 0.0f;
            }
        }

        if (spikeCooldownTimer > 0.0f) {
            spikeCooldownTimer = std::max(0.0f, spikeCooldownTimer - dt);
        }

        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        if (stateJustChanged && state == GhostActivityState::Surge && !activeSpike.active) {
            float entryProb = clampf(0.35f + 0.55f * profile.emfSpikeProbability * (0.4f + 0.6f * profile.ghostPower), 0.15f, 0.95f);
            if (unit(rng) < entryProb) {
                startSpike(state, rng);
                return;
            }
        }

        if (!activeSpike.active && spikeCooldownTimer <= 0.0f) {
            float stateMultiplier = (state == GhostActivityState::Surge) ? 1.45f
                                  : (state == GhostActivityState::Active) ? 0.85f
                                  : (state == GhostActivityState::Passive) ? 0.15f : 0.0f;
            if (stateMultiplier > 0.0f) {
                float perSecChance = profile.emfSpikeProbability * (0.55f + 0.45f * profile.ghostPower) * stateMultiplier * (0.65f + profile.emfActivityFrequency / 0.25f);
                float frameProb = 1.0f - std::exp(-perSecChance * dt);
                if (unit(rng) < frameProb) {
                    startSpike(state, rng);
                }
            }
        }
    }

    bool isSignalActive() const override {
        return active && activeSpike.active && activeSpike.evaluateEnvelope() > 0.01f;
    }
    Vec3 getSourcePosition() const override { return interactionPosition; }
    float getGhostPower() const override { return profile.ghostPower; }
    float getDetectionRadius() const override { return profile.emfDetectionRadius; }

    float sampleSignalStrengthAt(const Vec3& probePos) const override {
        if (!isSignalActive()) return 0.0f;
        float dist = (interactionPosition - probePos).length();
        const float radius = std::max(0.5f, profile.emfDetectionRadius);
        if (dist >= radius) return 0.0f;
        float inner = clampf(profile.emfInnerRadius, 0.1f, radius * 0.85f);
        float u = 1.0f - clampf((dist - inner) / std::max(0.1f, radius - inner), 0.0f, 1.0f);
        float falloff = u * u * (3.0f - 2.0f * u);
        float eventStrength = currentEffectiveIntensity + activeSpike.evaluateEnvelope();
        const float archetypePeakLimit = profile.hasEMFLevel5Evidence ? 4.28f : 3.82f;
        eventStrength = std::min(eventStrength, archetypePeakLimit);
        return clampf(eventStrength * falloff, 0.0f, 5.0f);
    }

    float getSignalFluctuationAt(const Vec3& probePos, float timeSeconds) const override {
        if (!isSignalActive()) return 0.0f;
        float dist = (interactionPosition - probePos).length();
        if (dist >= profile.emfDetectionRadius) return 0.0f;
        float inner = clampf(profile.emfInnerRadius, 0.1f, profile.emfDetectionRadius * 0.85f);
        float proximity = 1.0f - clampf((dist-inner) / std::max(0.1f,profile.emfDetectionRadius-inner), 0.0f, 1.0f);
        float instability = 1.0f - clampf(profile.signalStability, 0.0f, 1.0f);
        return (0.025f + 0.12f * instability) * (0.65f + profile.emfActivityFrequency) * proximity *
               std::sin(timeSeconds * 8.0f + pulsePhase);
    }

    float getCurrentEffectiveIntensity() const {
        const float limit = (profile.type == GhostType::Residual) ? 3.82f : 4.28f;
        return std::min(currentEffectiveIntensity + activeSpike.evaluateEnvelope(), limit);
    }
    bool isSpikeActive() const { return activeSpike.active; }
};

} // namespace paranormal

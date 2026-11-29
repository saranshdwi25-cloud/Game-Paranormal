#pragma once
#include <random>
#include <algorithm>
#include "../type/ghost_type.h"
#include "../type/ghost_profiles.h"

namespace paranormal {

struct ActivitySchedulerSnapshot {
    GhostActivityState state = GhostActivityState::Passive;
    float stateElapsedSec = 0.0f;
    float stateDurationSec = 10.0f;
    float totalInvestigationTimeSec = 0.0f;
    bool stateJustChanged = false;
    uint32_t transitionCount = 0;
};

class GhostActivityScheduler {
private:
    GhostProfile profile;
    GhostActivityState currentState = GhostActivityState::Passive;
    float stateTimer = 0.0f;
    float targetStateDuration = 10.0f;
    float totalElapsed = 0.0f;
    bool justTransitioned = false;
    uint32_t transitions = 0;

    static float sampleRange(std::mt19937& rng, float lo, float hi) {
        if (hi <= lo) return lo;
        std::uniform_real_distribution<float> dist(lo, hi);
        return dist(rng);
    }

    float computeDurationForState(GhostActivityState state, std::mt19937& rng) const {
        switch (state) {
            case GhostActivityState::Dormant:  return sampleRange(rng, profile.dormantMinSec, profile.dormantMaxSec);
            case GhostActivityState::Passive:  return sampleRange(rng, profile.passiveMinSec, profile.passiveMaxSec);
            case GhostActivityState::Active:   return sampleRange(rng, profile.activeMinSec, profile.activeMaxSec);
            case GhostActivityState::Surge:    return sampleRange(rng, profile.surgeMinSec, profile.surgeMaxSec);
            case GhostActivityState::Cooldown: return sampleRange(rng, profile.cooldownMinSec, profile.cooldownMaxSec);
            default:                           return 8.0f;
        }
    }

    GhostActivityState chooseNextState(std::mt19937& rng) const {
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        float roll = unit(rng);
        float escalation = 0.15f * clampf(totalElapsed / 300.0f, 0.0f, 1.0f);

        switch (currentState) {
            case GhostActivityState::Dormant:
                if (profile.type == GhostType::Poltergeist && roll < (0.35f + escalation)) {
                    return GhostActivityState::Active;
                }
                return GhostActivityState::Passive;

            case GhostActivityState::Passive: {
                float activeChance = clampf(0.55f + 0.30f * profile.ghostPower + escalation, 0.25f, 0.92f);
                return (roll < activeChance) ? GhostActivityState::Active : GhostActivityState::Dormant;
            }

            case GhostActivityState::Active: {
                float surgeChance = clampf(profile.surgeChanceFromActive + escalation, 0.05f, 0.88f);
                return (roll < surgeChance) ? GhostActivityState::Surge : GhostActivityState::Cooldown;
            }

            case GhostActivityState::Surge:
                return GhostActivityState::Cooldown;

            case GhostActivityState::Cooldown: {
                float passiveChance = (profile.type == GhostType::Residual) ? 0.38f : 0.68f;
                return (roll < passiveChance) ? GhostActivityState::Passive : GhostActivityState::Dormant;
            }

            default:
                return GhostActivityState::Passive;
        }
    }

public:
    void initialize(const GhostProfile& cfg, std::mt19937& rng) {
        profile = cfg;
        totalElapsed = 0.0f;
        stateTimer = 0.0f;
        transitions = 0;
        currentState = GhostActivityState::Passive;
        targetStateDuration = computeDurationForState(currentState, rng);
        justTransitioned = true;
    }

    void forceState(GhostActivityState nextState, std::mt19937& rng) {
        currentState = nextState;
        stateTimer = 0.0f;
        targetStateDuration = computeDurationForState(nextState, rng);
        justTransitioned = true;
        ++transitions;
    }

    void update(float dt, std::mt19937& rng) {
        justTransitioned = false;
        if (dt <= 0.0f) return;

        totalElapsed += dt;
        stateTimer += dt;
        if (stateTimer >= targetStateDuration) {
            GhostActivityState next = chooseNextState(rng);
            currentState = next;
            stateTimer = 0.0f;
            targetStateDuration = computeDurationForState(next, rng);
            justTransitioned = true;
            ++transitions;
        }
    }

    GhostActivityState getState() const { return currentState; }
    float getStateElapsed() const { return stateTimer; }
    float getStateDuration() const { return targetStateDuration; }
    float getTotalElapsed() const { return totalElapsed; }
    bool didJustTransition() const { return justTransitioned; }

    ActivitySchedulerSnapshot getSnapshot() const {
        return { currentState, stateTimer, targetStateDuration, totalElapsed, justTransitioned, transitions };
    }
};

} // namespace paranormal

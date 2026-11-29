#pragma once
#include <string>
#include <cmath>
#include <algorithm>
#include "../../../graphics/math3d.h"
#include "../../../player/controller.h"
#include "door_system.h"
#include "electricity_system.h"
#include "../scene_geometry.h"

namespace street21 {

enum class InteractableKind {
    None = 0,
    Door = 1,
    MainBreaker = 2,
    CircuitBreaker = 3,
    WallSwitch = 4
};

struct InteractionTarget {
    InteractableKind kind = InteractableKind::None;
    int index = -1;
    float distance = 999.0f;
    std::string prompt;

    bool isValid() const {
        return kind != InteractableKind::None && index >= 0;
    }
};

class WorldInteractionSystem {
private:
    InteractionTarget currentTarget;
    float maxInteractRange = 2.45f;

    static bool testRaySphere(
        const Vec3& origin,
        const Vec3& dir,
        const Vec3& center,
        float radius,
        float maxDist,
        float& outDist
    ) {
        Vec3 oc = center - origin;
        float t = dot3(oc, dir);
        if (t < 0.0f || t > maxDist) return false;
        Vec3 closest = origin + dir * t;
        Vec3 diff = center - closest;
        if (dot3(diff, diff) <= radius * radius) {
            outDist = t;
            return true;
        }
        return false;
    }

public:
    WorldInteractionSystem() {
        currentTarget.prompt.reserve(96);
    }

    const InteractionTarget& getTarget() const {
        return currentTarget;
    }

    void updateTarget(
        const FirstPersonController& player,
        const DoorSystem& doorSys,
        const ElectricitySystem& elecSys,
        const SceneGeometryBuffer& geometry
    ) {
        // Reset fields without replacing the std::string; retain its reserved
        // capacity so the per-frame targeting update does not free/reallocate.
        currentTarget.kind = InteractableKind::None;
        currentTarget.index = -1;
        currentTarget.distance = 999.0f;
        currentTarget.prompt.clear();
        Vec3 eye = player.eye();
        Vec3 fwd = player.forward().normalized();

        float bestScore = 1e9f;
        auto blocked = [&](float targetDistance) {
            for (const auto& c : geometry.colliders) {
                float lo=0.0f, hi=targetDistance;
                const float o[3]={eye.x,eye.y,eye.z}, d[3]={fwd.x,fwd.y,fwd.z};
                const float mn[3]={c.minX,c.minY,c.minZ}, mx[3]={c.maxX,c.maxY,c.maxZ};
                bool hit=true;
                for(int a=0;a<3;++a){
                    if(std::fabs(d[a])<1e-6f){if(o[a]<mn[a]||o[a]>mx[a]){hit=false;break;}}
                    else {float t1=(mn[a]-o[a])/d[a],t2=(mx[a]-o[a])/d[a];if(t1>t2)std::swap(t1,t2);lo=std::max(lo,t1);hi=std::min(hi,t2);if(lo>hi){hit=false;break;}}
                }
                if(hit && lo>0.04f && lo<targetDistance-0.42f) return true;
            }
            return false;
        };

        // 1. Check Interactive Doors
        for (size_t i = 0; i < doorSys.getDoorCount(); ++i) {
            const InteractiveDoor* d = doorSys.getDoor(static_cast<int>(i));
            if (!d) continue;

            Vec3 center = d->getDoorCenter();
            float hitDist = 0.0f;
            if (testRaySphere(eye, fwd, center, 0.34f, d->interactionRange, hitDist) && !blocked(hitDist)) {
                if (hitDist < bestScore) {
                    bestScore = hitDist;
                    currentTarget.kind = InteractableKind::Door;
                    currentTarget.index = d->id;
                    currentTarget.distance = hitDist;
                    currentTarget.prompt = doorSys.getPromptText(d->id);
                }
            }
        }

        // 2. Check Main Electrical Breaker
        {
            float hitDist = 0.0f;
            if (testRaySphere(eye, fwd, elecSys.getMainBreakerPos(), 0.16f, maxInteractRange, hitDist) && !blocked(hitDist)) {
                if (hitDist < bestScore) {
                    bestScore = hitDist;
                    currentTarget.kind = InteractableKind::MainBreaker;
                    currentTarget.index = 0;
                    currentTarget.distance = hitDist;
                    currentTarget.prompt = elecSys.isMainBreakerOn() ? "MAIN BREAKER: OFF" : "MAIN BREAKER: ON";
                }
            }
        }

        // 3. Check 6 Individual Circuit Breakers
        for (int c = 0; c < 6; ++c) {
            const CircuitBreaker& cb = elecSys.getCircuit(c);
            float hitDist = 0.0f;
            if (testRaySphere(eye, fwd, cb.switchWorldPos, 0.10f, maxInteractRange, hitDist) && !blocked(hitDist)) {
                if (hitDist < bestScore) {
                    bestScore = hitDist;
                    currentTarget.kind = InteractableKind::CircuitBreaker;
                    currentTarget.index = c;
                    currentTarget.distance = hitDist;
                    currentTarget.prompt.assign("BREAKER: ");
                    currentTarget.prompt.append(cb.name);
                }
            }
        }

        // 4. Check Wall Light Switches
        for (size_t s = 0; s < elecSys.getSwitchCount(); ++s) {
            const WallLightSwitch& sw = elecSys.getSwitch(s);
            float hitDist = 0.0f;
            if (testRaySphere(eye, fwd, sw.worldPos, 0.13f, maxInteractRange, hitDist) && !blocked(hitDist)) {
                if (hitDist < bestScore) {
                    bestScore = hitDist;
                    currentTarget.kind = InteractableKind::WallSwitch;
                    currentTarget.index = sw.id;
                    currentTarget.distance = hitDist;
                    currentTarget.prompt.assign(sw.switchOn ? "SWITCH OFF: " : "SWITCH ON: ");
                    currentTarget.prompt.append(sw.name);
                }
            }
        }
    }

    bool triggerInteraction(DoorSystem& doorSys, ElectricitySystem& elecSys) {
        if (!currentTarget.isValid()) return false;

        switch (currentTarget.kind) {
            case InteractableKind::Door:
                return doorSys.toggleDoor(currentTarget.index);

            case InteractableKind::MainBreaker:
                elecSys.toggleMainBreaker();
                return true;

            case InteractableKind::CircuitBreaker:
                elecSys.toggleCircuitBreaker(static_cast<CircuitID>(currentTarget.index));
                return true;

            case InteractableKind::WallSwitch:
                elecSys.toggleWallSwitch(currentTarget.index);
                return true;

            default:
                return false;
        }
    }
};

} // namespace street21

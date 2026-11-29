#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include "../../graphics/math3d.h"
#include "../../graphics/material_system.h"
#include "../../World/21st_street/scene_geometry.h"
#include "../../World/21st_street/location_config.h"
#include "../../World/21st_street/systems/spatial_grid.h"
#include "../../ghosts/world/house_room_registry.h"

struct ColdSpotAnomaly {
    Vec3 position = Vec3(-5.5f, 1.3f, 4.0f);
    float radius = 4.2f;
    float temperatureOffsetC = -15.5f;
    float falloffPower = 1.45f;
    bool active = true;
    bool restrictToRoom = false;
    bool roomWide = false;
    float roomMinX = 0.0f, roomMaxX = 0.0f;
    float roomMinZ = 0.0f, roomMaxZ = 0.0f;
};

struct TemperatureRaycastHit {
    bool valid = false;
    float distance = 0.0f;
    Vec3 hitPoint;
    WorldMaterialType material = WorldMaterialType::DampEarthGround;
    std::string zoneName;
    float temperatureC = 20.0f;
};

class IRThermometerSensor {
private:
    std::vector<ColdSpotAnomaly> coldSpots;
    const paranormal::HouseRoomRegistry* roomRegistry = nullptr;

    bool hasValidReading = false;
    bool isHolding = false;
    float holdRemainingSeconds = 0.0f;
    float holdDurationSeconds = 6.0f;

    float rawTemperatureC = 20.0f;
    float displayedTemperatureC = 20.0f;
    float lastHitDistance = 0.0f;
    std::string lastZoneName = "NONE";
    float maxRangeMeters = 14.0f;

    static bool intersectRayAABB(
        const Vec3& origin,
        const Vec3& dir,
        float minX, float maxX,
        float minY, float maxY,
        float minZ, float maxZ,
        float maxDist,
        float& outT
    ) {
        float tMin = 0.0f;
        float tMax = maxDist;

        auto slab = [&](float orig, float d, float lo, float hi) -> bool {
            if (std::fabs(d) < 1e-6f) {
                return (orig >= lo && orig <= hi);
            }
            float invD = 1.0f / d;
            float t1 = (lo - orig) * invD;
            float t2 = (hi - orig) * invD;
            if (t1 > t2) std::swap(t1, t2);
            tMin = std::max(tMin, t1);
            tMax = std::min(tMax, t2);
            return tMin <= tMax;
        };

        if (!slab(origin.x, dir.x, minX, maxX)) return false;
        if (!slab(origin.y, dir.y, minY, maxY)) return false;
        if (!slab(origin.z, dir.z, minZ, maxZ)) return false;

        outT = tMin;
        return outT >= 0.05f && outT <= maxDist;
    }

    std::string classifyZoneAndBaseTemp(
        const Vec3& p,
        const street21::LocationConfig& cfg,
        float& outBaseTempC
    ) const {
        bool insideHouse = (p.x >= cfg.houseMinX && p.x <= cfg.houseMaxX &&
                            p.z >= cfg.houseMinZ && p.z <= cfg.houseMaxZ &&
                            p.y <= cfg.floorTopY + cfg.wallHeight + 0.15f);

        if (!insideHouse) {
            outBaseTempC = 14.2f - 0.6f * clampf((p.z - cfg.houseMaxZ) / 14.0f, 0.0f, 1.0f);
            return "EXTERIOR STREET";
        }
        if (roomRegistry) {
            int index=roomRegistry->findRoomIndexAt(p,true);
            if(index>=0 && static_cast<size_t>(index)<roomRegistry->getRooms().size()) {
                const auto& room=roomRegistry->getRooms()[static_cast<size_t>(index)];
                switch(room.id) {
                    case paranormal::HouseRoomID::LivingRoom: outBaseTempC=20.8f; break;
                    case paranormal::HouseRoomID::Study: outBaseTempC=21.6f; break;
                    case paranormal::HouseRoomID::GuestBedroom: outBaseTempC=19.4f; break;
                    case paranormal::HouseRoomID::DiningRoom: outBaseTempC=21.2f; break;
                    case paranormal::HouseRoomID::Kitchen: outBaseTempC=22.4f; break;
                    case paranormal::HouseRoomID::Bathroom: outBaseTempC=18.8f; break;
                    case paranormal::HouseRoomID::UtilityRoom: outBaseTempC=17.6f; break;
                    case paranormal::HouseRoomID::MainHallway: outBaseTempC=16.8f; break;
                    case paranormal::HouseRoomID::EntranceFoyer: outBaseTempC=18.2f; break;
                    default: outBaseTempC=18.0f; break;
                }
                return room.name;
            }
        }

        if (p.x < -2.0f) {
            if (p.z >= 0.5f) {
                outBaseTempC = 20.8f;
                return "LIVING ROOM";
            } else if (p.z >= -3.2f) {
                outBaseTempC = 21.6f;
                return "STUDY";
            } else {
                outBaseTempC = 19.4f;
                return "GUEST BEDROOM";
            }
        } else if (p.x > 2.0f) {
            if (p.z >= 1.5f) {
                outBaseTempC = 21.2f;
                return "DINING ROOM";
            } else if (p.z >= -3.2f) {
                outBaseTempC = 22.4f;
                return "KITCHEN";
            } else if (p.x < 6.0f) {
                outBaseTempC = 18.8f;
                return "BATHROOM";
            } else {
                outBaseTempC = 17.6f;
                return "UTILITY ROOM";
            }
        } else {
            if (p.z >= 4.2f) {
                outBaseTempC = 18.2f;
                return "ENTRANCE FOYER";
            } else {
                outBaseTempC = 16.8f;
                return "MAIN HALLWAY";
            }
        }
    }

    static float materialThermalOffset(WorldMaterialType mat) {
        switch (mat) {
            case WorldMaterialType::RustedIronMetal:   return -1.4f;
            case WorldMaterialType::WeatheredConcrete: return -0.8f;
            case WorldMaterialType::AgedTimberWood:    return  0.4f;
            case WorldMaterialType::LanternBeacon:     return  6.5f;
            case WorldMaterialType::DampEarthGround:   return -1.1f;
            default:                                   return  0.0f;
        }
    }

    float applyColdSpots(const Vec3& hitPos, float ambientTempC) const {
        float temp = ambientTempC;
        for (size_t i = 0; i < coldSpots.size(); ++i) {
            const ColdSpotAnomaly& cs = coldSpots[i];
            if (!cs.active || cs.radius <= 0.05f) continue;
            if (cs.restrictToRoom &&
                (hitPos.x < cs.roomMinX - 0.22f || hitPos.x > cs.roomMaxX + 0.22f ||
                 hitPos.z < cs.roomMinZ - 0.22f || hitPos.z > cs.roomMaxZ + 0.22f)) {
                continue;
            }

            if (cs.roomWide) {
                temp += cs.temperatureOffsetC;
                continue;
            }
            Vec3 delta = hitPos - cs.position;
            float distSq = dot3(delta, delta);
            if (distSq < cs.radius * cs.radius) {
                float dist = std::sqrt(distSq);
                float u = 1.0f - clampf(dist / cs.radius, 0.0f, 1.0f);
                float smooth = u * u * (3.0f - 2.0f * u);
                float weight = 0.5f * smooth + 0.5f * std::pow(u, cs.falloffPower);
                temp += cs.temperatureOffsetC * weight;
            }
        }
        return temp;
    }

public:
    void setRoomRegistry(const paranormal::HouseRoomRegistry* registry) { roomRegistry=registry; }

    void initializeDefaultAnomalies(const street21::LocationConfig& cfg) {
        coldSpots.clear();

        ColdSpotAnomaly livingAnomaly;
        livingAnomaly.position = cfg.emfAnomalyPos;
        livingAnomaly.radius = 4.6f;
        livingAnomaly.temperatureOffsetC = -15.8f;
        livingAnomaly.falloffPower = 1.4f;
        livingAnomaly.active = true;
        coldSpots.push_back(livingAnomaly);

        ColdSpotAnomaly hallDraft;
        hallDraft.position = Vec3(-1.2f, 1.2f, -5.2f);
        hallDraft.radius = 3.2f;
        hallDraft.temperatureOffsetC = -11.2f;
        hallDraft.falloffPower = 1.5f;
        hallDraft.active = true;
        coldSpots.push_back(hallDraft);
    }

    void addColdSpot(const ColdSpotAnomaly& anomaly) {
        coldSpots.push_back(anomaly);
    }

    void clearColdSpots() {
        coldSpots.clear();
        coldSpots.reserve(9);
    }

    void setRoomTemperatureAnomaly(size_t index, const ColdSpotAnomaly& anomaly) {
        if (index >= 9) return;
        if (coldSpots.capacity() < 9) coldSpots.reserve(9);
        if (coldSpots.size() <= index) coldSpots.resize(index + 1);
        coldSpots[index] = anomaly;
    }

    // Zero-allocation single-anomaly update used by GhostTemperatureActivity
    void setPrimaryColdSpot(const ColdSpotAnomaly& anomaly) {
        if (coldSpots.empty()) {
            coldSpots.push_back(anomaly);
        } else {
            if (coldSpots.size() > 1) {
                coldSpots.resize(1);
            }
            coldSpots[0] = anomaly;
        }
    }

    size_t getColdSpotCount() const {
        return coldSpots.size();
    }

    TemperatureRaycastHit raycastSurface(
        const Vec3& rayOrigin,
        const Vec3& rayDir,
        const SceneGeometryBuffer& geom,
        const street21::LocationConfig& cfg,
        const street21::SpatialGrid2D* grid = nullptr
    ) const {
        TemperatureRaycastHit best;
        Vec3 dir = rayDir.normalized();
        if (dir.length() < 0.001f) return best;

        float bestT = maxRangeMeters;
        bool hitFound = false;
        WorldMaterialType hitMat = WorldMaterialType::WeatheredConcrete;

        // 1. Accelerated spatial-grid collider query (with fallback linear scan if grid is null)
        if (grid != nullptr) {
            float gridT = maxRangeMeters;
            int hitIdx = -1;
            if (grid->raycastColliders(geom.colliders, rayOrigin, dir, maxRangeMeters, gridT, hitIdx)) {
                bestT = gridT;
                hitFound = true;
                hitMat = (geom.colliders[static_cast<size_t>(hitIdx)].dynamicDoorIndex >= 0)
                    ? WorldMaterialType::AgedTimberWood
                    : WorldMaterialType::WeatheredConcrete;
            }
        } else {
            for (size_t i = 0; i < geom.colliders.size(); ++i) {
                const ColliderBox2D& c = geom.colliders[i];
                float t = 0.0f;
                if (intersectRayAABB(rayOrigin, dir, c.minX, c.maxX, c.minY, c.maxY, c.minZ, c.maxZ, bestT, t)) {
                    bestT = t;
                    hitFound = true;
                    hitMat = (c.dynamicDoorIndex >= 0)
                        ? WorldMaterialType::AgedTimberWood
                        : WorldMaterialType::WeatheredConcrete;
                }
            }
        }

        // 2. Ground / floor planes
        const float floorPlanes[2] = {cfg.groundY, cfg.floorTopY};
        for (int p = 0; p < 2; ++p) {
            float planeY = floorPlanes[p];
            if (std::fabs(dir.y) > 1e-5f) {
                float t = (planeY - rayOrigin.y) / dir.y;
                if (t >= 0.05f && t < bestT) {
                    Vec3 hp = rayOrigin + dir * t;
                    bool insideHouse = (hp.x >= cfg.houseMinX && hp.x <= cfg.houseMaxX &&
                                        hp.z >= cfg.houseMinZ && hp.z <= cfg.houseMaxZ);
                    if ((p == 1 && insideHouse) || (p == 0 && !insideHouse)) {
                        bestT = t;
                        hitFound = true;
                        hitMat = insideHouse ? WorldMaterialType::AgedTimberWood : WorldMaterialType::DampEarthGround;
                    }
                }
            }
        }

        // 3. Ceiling plane
        float ceilY = cfg.floorTopY + cfg.wallHeight;
        if (std::fabs(dir.y) > 1e-5f) {
            float t = (ceilY - rayOrigin.y) / dir.y;
            if (t >= 0.05f && t < bestT) {
                Vec3 hp = rayOrigin + dir * t;
                if (hp.x >= cfg.houseMinX && hp.x <= cfg.houseMaxX &&
                    hp.z >= cfg.houseMinZ && hp.z <= cfg.houseMaxZ) {
                    bestT = t;
                    hitFound = true;
                    hitMat = WorldMaterialType::WeatheredConcrete;
                }
            }
        }

        if (!hitFound) {
            return best;
        }

        best.valid = true;
        best.distance = bestT;
        best.hitPoint = rayOrigin + dir * bestT;
        best.material = hitMat;

        float baseTemp = 20.0f;
        best.zoneName = classifyZoneAndBaseTemp(best.hitPoint, cfg, baseTemp);
        float matTemp = baseTemp + materialThermalOffset(hitMat);
        best.temperatureC = applyColdSpots(best.hitPoint, matTemp);
        return best;
    }

    void triggerMeasurement(
        const Vec3& rayOrigin,
        const Vec3& rayDir,
        const SceneGeometryBuffer& geom,
        const street21::LocationConfig& cfg,
        const street21::SpatialGrid2D* grid = nullptr
    ) {
        TemperatureRaycastHit hit = raycastSurface(rayOrigin, rayDir, geom, cfg, grid);
        if (!hit.valid) {
            hasValidReading = false;
            isHolding = true;
            holdRemainingSeconds = 2.5f;
            lastHitDistance = 0.0f;
            lastZoneName = "OUT OF RANGE";
            return;
        }

        hasValidReading = true;
        rawTemperatureC = hit.temperatureC;
        displayedTemperatureC = hit.temperatureC;
        lastHitDistance = hit.distance;
        lastZoneName = hit.zoneName;
        isHolding = true;
        holdRemainingSeconds = holdDurationSeconds;
    }

    void update(
        float dt,
        bool continuousScan,
        const Vec3& rayOrigin,
        const Vec3& rayDir,
        const SceneGeometryBuffer& geom,
        const street21::LocationConfig& cfg,
        const street21::SpatialGrid2D* grid = nullptr
    ) {
        if (dt <= 0.0f) return;

        if (continuousScan) {
            TemperatureRaycastHit hit = raycastSurface(rayOrigin, rayDir, geom, cfg, grid);
            if (hit.valid) {
                if (!hasValidReading) {
                    displayedTemperatureC = hit.temperatureC;
                } else {
                    float alpha = 1.0f - std::exp(-10.0f * dt);
                    displayedTemperatureC += (hit.temperatureC - displayedTemperatureC) * alpha;
                }
                hasValidReading = true;
                rawTemperatureC = hit.temperatureC;
                lastHitDistance = hit.distance;
                lastZoneName = hit.zoneName;
                isHolding = false;
                holdRemainingSeconds = 0.0f;
            } else {
                hasValidReading = false;
                isHolding = false;
                lastZoneName = "OUT OF RANGE";
            }
            return;
        }

        if (isHolding && holdRemainingSeconds > 0.0f) {
            holdRemainingSeconds = std::max(0.0f, holdRemainingSeconds - dt);
            if (holdRemainingSeconds <= 0.0f) {
                isHolding = false;
                hasValidReading = false;
                lastZoneName = "READY";
            }
        }
    }

    bool isReadingValid() const { return hasValidReading; }
    bool isHoldActive() const { return isHolding; }
    float getTemperatureC() const { return displayedTemperatureC; }
    float getHitDistance() const { return lastHitDistance; }
    const std::string& getLastZoneName() const { return lastZoneName; }
};

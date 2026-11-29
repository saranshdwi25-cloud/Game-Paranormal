#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include <random>
#include "../../graphics/math3d.h"
#include "../../hunting_gadgets/ir_thermometer/ir_thermometer_sensor.h"
#include "../type/ghost_type.h"
#include "../type/ghost_profiles.h"
#include "../world/house_room_registry.h"

namespace paranormal {

// Temperature anomalies are room-wide and follow the ghost physical position.
// The manager supplies the ghost current room index; abandoned rooms recover slowly.
class GhostTemperatureActivity {
private:
    GhostProfile profile;
    std::array<RoomBounds, 9> rooms;
    std::array<bool, 9> roomValid{};
    std::array<float, 9> roomOffsets{};
    std::array<ColdSpotAnomaly, 9> anomalies{};
    bool initialized = false;

public:
    void initialize(const GhostProfile& cfg, const Vec3&) {
        profile = cfg;
        initialized = true;
        roomOffsets.fill(0.0f);
        for (size_t i = 0; i < anomalies.size(); ++i) {
            anomalies[i] = ColdSpotAnomaly{};
            anomalies[i].active = false;
            anomalies[i].roomWide = true;
        }
    }

    void setRoomDefinition(size_t index, const RoomBounds& room) {
        if (index >= rooms.size()) return;
        rooms[index] = room;
        roomValid[index] = true;
        ColdSpotAnomaly& a = anomalies[index];
        a.position = Vec3((room.minX + room.maxX) * 0.5f,
                          room.floorY + 1.0f,
                          (room.minZ + room.maxZ) * 0.5f);
        a.radius = 100.0f;
        a.roomWide = true;
        a.restrictToRoom = true;
        a.roomMinX = room.minX; a.roomMaxX = room.maxX;
        a.roomMinZ = room.minZ; a.roomMaxZ = room.maxZ;
    }

    void update(float dt, GhostActivityState state, bool, std::mt19937&, int ghostRoomIndex) {
        if (!initialized || dt <= 0.0f) return;

        // Evidence thresholds are designed against the coldest room/material baseline.
        // Wraith reaches <= 0 C quickly in its occupied room; other types stay above 0 C.
        float target = 0.0f;
        if (profile.type == GhostType::Wraith) {
            switch (state) {
                case GhostActivityState::Dormant:  target = -18.5f; break;
                case GhostActivityState::Passive:  target = -19.0f; break;
                case GhostActivityState::Active:   target = -20.0f; break;
                case GhostActivityState::Surge:    target = -22.0f; break;
                case GhostActivityState::Cooldown: target = -17.8f; break;
                default: target = -19.0f; break;
            }
        } else {
            switch (state) {
                case GhostActivityState::Dormant:  target = -2.5f; break;
                case GhostActivityState::Passive:  target = -8.0f; break;
                case GhostActivityState::Active:   target = -14.8f; break;
                case GhostActivityState::Surge:    target = -14.8f; break;
                case GhostActivityState::Cooldown: target = -6.5f; break;
                default: target = -8.0f; break;
            }
        }

        if (profile.type == GhostType::Wraith) {
            const float radiusScale=clampf(profile.coldSpotRadius/3.8f,1.0f,1.18f);
            target *= radiusScale;
        } else {
            const float radiusScale=clampf(profile.coldSpotRadius/3.2f,0.75f,1.0f);
            target *= radiusScale;
        }
        for (size_t i = 0; i < roomOffsets.size(); ++i) {
            if (!roomValid[i]) continue;
            float roomTarget = (static_cast<int>(i) == ghostRoomIndex) ? target : 0.0f;
            // Profile duration and radius tune how quickly a room-wide cold anomaly develops.
            float durationScale=clampf(12.0f/std::max(1.0f,profile.coldSpotDuration),0.80f,1.35f);
            float baseBuildRate=(profile.type == GhostType::Wraith) ? 1.25f : 0.42f;
            float warmRate=clampf(1.0f/std::max(1.0f,profile.coldSpotDuration),0.035f,0.18f);
            float rate = (roomTarget < roomOffsets[i]) ? baseBuildRate*durationScale : warmRate;
            float alpha = 1.0f - std::exp(-rate * dt);
            roomOffsets[i] += (roomTarget - roomOffsets[i]) * alpha;

            anomalies[i].temperatureOffsetC = roomOffsets[i];
            anomalies[i].active = std::fabs(roomOffsets[i]) > 0.08f;
            anomalies[i].roomWide = true;
            anomalies[i].restrictToRoom = true;
        }
    }

    void syncToThermometer(IRThermometerSensor& sensor) const {
        if (!initialized) return;
        for (size_t i = 0; i < anomalies.size(); ++i) {
            if (roomValid[i]) sensor.setRoomTemperatureAnomaly(i, anomalies[i]);
        }
    }

    float getRoomOffset(size_t index) const {
        return index < roomOffsets.size() ? roomOffsets[index] : 0.0f;
    }

    // Largest active room-wide temperature offset, used by the debug overlay.
    float getMaximumRoomTemperatureOffsetC() const {
        float result = 0.0f;
        for (size_t i = 0; i < roomOffsets.size(); ++i) {
            if (roomValid[i]) result = std::min(result, roomOffsets[i]);
        }
        return result;
    }
};
} // namespace paranormal

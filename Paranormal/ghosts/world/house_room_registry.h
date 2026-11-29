#pragma once
#include <vector>
#include <string>
#include <random>
#include <cmath>
#include <algorithm>
#include "../../graphics/math3d.h"
#include "../../World/21st_street/location_config.h"
#include "../../World/21st_street/scene_geometry.h"
#include "room_selection.h"

namespace paranormal {

enum class HouseRoomID : int {
    LivingRoom = 0,
    Study = 1,
    GuestBedroom = 2,
    DiningRoom = 3,
    Kitchen = 4,
    Bathroom = 5,
    UtilityRoom = 6,
    MainHallway = 7,
    EntranceFoyer = 8,
    Count = 9
};

struct RoomBounds {
    HouseRoomID id = HouseRoomID::LivingRoom;
    std::string name;
    float minX = 0.0f;
    float maxX = 0.0f;
    float minZ = 0.0f;
    float maxZ = 0.0f;
    float floorY = 0.22f;
    float ceilingY = 3.37f;
    float spawnHeightOffset = 1.15f;
};

struct SpawnValidationResult {
    bool valid = false;
    HouseRoomID roomId = HouseRoomID::LivingRoom;
    std::string roomName = "NONE";
    Vec3 position = Vec3(0.0f, 1.37f, 0.0f);
    int candidateAttempts = 0;
};

class HouseRoomRegistry {
private:
    std::vector<RoomBounds> rooms;

    static bool aabbOverlap2D(
        float aMinX, float aMaxX, float aMinZ, float aMaxZ,
        float bMinX, float bMaxX, float bMinZ, float bMaxZ
    ) {
        return (aMinX < bMaxX) && (aMaxX > bMinX) && (aMinZ < bMaxZ) && (aMaxZ > bMinZ);
    }

public:
    void buildFromConfig(const street21::LocationConfig& cfg) {
        rooms.clear();
        rooms.reserve(static_cast<size_t>(HouseRoomID::Count));

        const float fy = cfg.floorTopY;
        const float cy = fy + cfg.wallHeight;
        const float extMargin = cfg.wallThickness * 0.5f + 0.06f;
        const float intHalf = cfg.interiorWallThickness * 0.5f + 0.03f;

        const float westExtX  = cfg.houseMinX + extMargin;
        const float eastExtX  = cfg.houseMaxX - extMargin;
        const float southExtZ = cfg.houseMaxZ - extMargin;
        const float northExtZ = cfg.houseMinZ + extMargin;

        rooms.push_back({ HouseRoomID::LivingRoom,    "LIVING ROOM",    westExtX, -2.0f - intHalf,  0.50f + intHalf, southExtZ,       fy, cy, 1.15f });
        rooms.push_back({ HouseRoomID::Study,         "STUDY",          westExtX, -2.0f - intHalf, -3.20f + intHalf,  0.50f - intHalf, fy, cy, 1.15f });
        rooms.push_back({ HouseRoomID::GuestBedroom,  "GUEST BEDROOM",  westExtX, -2.0f - intHalf,  northExtZ,       -3.20f - intHalf, fy, cy, 1.15f });
        rooms.push_back({ HouseRoomID::DiningRoom,    "DINING ROOM",    2.0f + intHalf, eastExtX,   1.50f + intHalf, southExtZ,       fy, cy, 1.15f });
        rooms.push_back({ HouseRoomID::Kitchen,       "KITCHEN",        2.0f + intHalf, eastExtX,  -3.20f + intHalf,  1.50f - intHalf, fy, cy, 1.15f });
        rooms.push_back({ HouseRoomID::Bathroom,      "BATHROOM",       2.0f + intHalf, 6.0f - intHalf, northExtZ,   -3.20f - intHalf, fy, cy, 1.15f });
        rooms.push_back({ HouseRoomID::UtilityRoom,   "UTILITY ROOM",   6.0f + intHalf, eastExtX,   northExtZ,       -3.20f - intHalf, fy, cy, 1.15f });
        rooms.push_back({ HouseRoomID::MainHallway,   "MAIN HALLWAY",  -2.0f + intHalf, 2.0f - intHalf, northExtZ,    4.20f - 0.10f,   fy, cy, 1.15f });
        rooms.push_back({ HouseRoomID::EntranceFoyer, "ENTRANCE FOYER",-2.0f + intHalf, 2.0f - intHalf, 4.20f + 0.10f, southExtZ - 0.25f, fy, cy, 1.15f });
    }

    // Resolve small wall-thickness gaps consistently for ghost, IR and journal systems.
    int findRoomIndexAt(const Vec3& p, bool nearestInsideHouse = true) const {
        for (size_t i=0;i<rooms.size();++i) {
            const RoomBounds& r=rooms[i];
            if(p.x>=r.minX && p.x<=r.maxX && p.z>=r.minZ && p.z<=r.maxZ) return static_cast<int>(i);
        }
        if (!nearestInsideHouse || rooms.empty()) return -1;
        const RoomBounds* nearest=nullptr; float best=1.0e30f; int bestIndex=-1;
        for(size_t i=0;i<rooms.size();++i){
            const RoomBounds& r=rooms[i];
            float cx=(r.minX+r.maxX)*0.5f, cz=(r.minZ+r.maxZ)*0.5f;
            float dx=p.x-cx, dz=p.z-cz, d=dx*dx+dz*dz;
            if(d<best){best=d;nearest=&r;bestIndex=static_cast<int>(i);}
        }
        return nearest ? bestIndex : -1;
    }

    size_t getRoomCount() const { return rooms.size(); }
    const std::vector<RoomBounds>& getRooms() const { return rooms; }

    const RoomBounds* findRoom(HouseRoomID id) const {
        for (size_t i = 0; i < rooms.size(); ++i) {
            if (rooms[i].id == id) return &rooms[i];
        }
        return nullptr;
    }

    bool isPositionValidInRoom(
        const Vec3& pos,
        const RoomBounds& room,
        const SceneGeometryBuffer& geom,
        const street21::LocationConfig& cfg,
        float clearanceRadius = 0.42f
    ) const {
        const float housePad = cfg.wallThickness * 0.5f + clearanceRadius;
        if (pos.x < cfg.houseMinX + housePad || pos.x > cfg.houseMaxX - housePad ||
            pos.z < cfg.houseMinZ + housePad || pos.z > cfg.houseMaxZ - housePad) {
            return false;
        }

        if (pos.x < room.minX + clearanceRadius || pos.x > room.maxX - clearanceRadius ||
            pos.z < room.minZ + clearanceRadius || pos.z > room.maxZ - clearanceRadius) {
            return false;
        }

        if (pos.y < room.floorY + 0.45f || pos.y > room.ceilingY - 0.45f) {
            return false;
        }

        const float pMinX = pos.x - clearanceRadius;
        const float pMaxX = pos.x + clearanceRadius;
        const float pMinZ = pos.z - clearanceRadius;
        const float pMaxZ = pos.z + clearanceRadius;

        for (size_t i = 0; i < geom.colliders.size(); ++i) {
            const ColliderBox2D& c = geom.colliders[i];
            if (c.minY > room.floorY + 2.10f) continue;

            float extra = (c.dynamicDoorIndex >= 0) ? 0.45f : 0.04f;
            if (aabbOverlap2D(
                    pMinX, pMaxX, pMinZ, pMaxZ,
                    c.minX - extra, c.maxX + extra, c.minZ - extra, c.maxZ + extra)) {
                return false;
            }
        }
        return true;
    }

    bool findValidSpawnInRoom(
        const RoomBounds& room,
        const SceneGeometryBuffer& geom,
        const street21::LocationConfig& cfg,
        std::mt19937& rng,
        SpawnValidationResult& outResult
    ) const {
        const float margin = 0.45f;
        float loX = room.minX + margin;
        float hiX = room.maxX - margin;
        float loZ = room.minZ + margin;
        float hiZ = room.maxZ - margin;
        if (hiX <= loX || hiZ <= loZ) return false;

        std::uniform_real_distribution<float> distX(loX, hiX);
        std::uniform_real_distribution<float> distZ(loZ, hiZ);
        const float spawnY = room.floorY + room.spawnHeightOffset;

        for (int attempt = 1; attempt <= 48; ++attempt) {
            Vec3 cand(distX(rng), spawnY, distZ(rng));
            if (isPositionValidInRoom(cand, room, geom, cfg, 0.42f)) {
                outResult.valid = true;
                outResult.roomId = room.id;
                outResult.roomName = room.name;
                outResult.position = cand;
                outResult.candidateAttempts = attempt;
                return true;
            }
        }

        const int stepsX = 9;
        const int stepsZ = 9;
        for (int clearancePass = 0; clearancePass < 2; ++clearancePass) {
            const float clearance = clearancePass == 0 ? 0.34f : 0.24f;
            for (int iz = 0; iz <= stepsZ; ++iz) {
                float z = loZ + (hiZ - loZ) * (static_cast<float>(iz) / static_cast<float>(stepsZ));
                for (int ix = 0; ix <= stepsX; ++ix) {
                    float x = loX + (hiX - loX) * (static_cast<float>(ix) / static_cast<float>(stepsX));
                    Vec3 cand(x, spawnY, z);
                    if (isPositionValidInRoom(cand, room, geom, cfg, clearance)) {
                        outResult.valid = true;
                        outResult.roomId = room.id;
                        outResult.roomName = room.name;
                        outResult.position = cand;
                        outResult.candidateAttempts = 49 + clearancePass * 100 + iz * (stepsX + 1) + ix;
                        return true;
                    }
                }
            }
        }
        return false;
    }
};

} // namespace paranormal

#pragma once
#include <random>
#include <algorithm>
#include <vector>
#include <string>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <utility>

#include "../graphics/math3d.h"
#include "../World/21st_street/21st_street.h"
#include "../hunting_gadgets/emf_metre/emf.h"
#include "../hunting_gadgets/ir_thermometer/ir_thermometer.h"

#include "type/ghost_type.h"
#include "type/ghost_profiles.h"
#include "type/residual_ghost.h"
#include "type/poltergeist.h"
#include "type/wraith.h"
#include "type/hollow.h"
#include "type/stalker.h"
#include "type/warden.h"
#include "type/mimic.h"
#include "world/house_room_registry.h"
#include "mechanics/activity_scheduler.h"
#include "mechanics/emf_activity.h"
#include "mechanics/temp_activity.h"

namespace paranormal {

struct GhostInvestigationConfig {
    bool useDeterministicSeed = false;
    uint32_t deterministicSeed = 21001u;

    bool overrideGhostType = false;
    GhostType forcedGhostType = GhostType::Residual;

    bool overrideGhostPower = false;
    float forcedGhostPower = 0.50f;

    bool overrideRoom = false;
    HouseRoomID forcedRoom = HouseRoomID::LivingRoom;
};

struct ActiveGhostEntity {
    bool active = false;
    uint32_t investigationSeed = 0;
    GhostProfile profile;
    HouseRoomID assignedRoomId = HouseRoomID::LivingRoom;
    std::string assignedRoomName = "NONE";
    // The favourite location is locked for the whole investigation.
    Vec3 spawnPosition = Vec3(0.0f, 1.37f, 0.0f);
    Vec3 favouriteLocationPosition = Vec3(0.0f, 1.37f, 0.0f);

    // Physical ghost movement is independent from EMF/temperature activity.
    Vec3 physicalPosition = Vec3(0.0f, 1.37f, 0.0f);
    Vec3 wanderTarget = Vec3(0.0f, 1.37f, 0.0f);
    bool wandering = false;
    float wanderPauseTimer = 0.0f;
    int spawnValidationAttempts = 0;
    int spawnableRoomCount = 0;
};

class GhostManager {
private:
    std::mt19937 rng;
    HouseRoomRegistry roomRegistry;
    ActiveGhostEntity activeGhost;
    GhostActivityScheduler scheduler;
    GhostEMFActivity emfActivity;
    GhostTemperatureActivity tempActivity;

    GhostInvestigationConfig investigationConfig;
    bool debugOverlayVisible = false;
    bool playerWasInFavouriteRoom = false;
    bool favouriteRoomDiscovered = false;
    float favouriteRoomEntrySpikeCooldown = 0.0f;
    uint32_t investigationCounter = 0;
    int previousFavouriteRoomId = -1;
    int lastSpawnableRoomCount = 0;
    GhostType mimicMovementStyle = GhostType::Residual;
    street21::LocationConfig activeWorldConfig;

    static GhostProfile buildProfileForType(GhostType type, float power) {
        switch (type) {
            case GhostType::Residual:    return ResidualGhostArchetype::buildProfile(power);
            case GhostType::Poltergeist: return PoltergeistArchetype::buildProfile(power);
            case GhostType::Wraith:      return WraithArchetype::buildProfile(power);
            case GhostType::Hollow:      return HollowArchetype::buildProfile(power);
            case GhostType::Stalker:     return StalkerArchetype::buildProfile(power);
            case GhostType::Warden:      return WardenArchetype::buildProfile(power);
            case GhostType::Mimic:       return MimicArchetype::buildProfile(power);
            default:                     return ResidualGhostArchetype::buildProfile(power);
        }
    }

    uint32_t createSeed() {
        if (investigationConfig.useDeterministicSeed) {
            return investigationConfig.deterministicSeed;
        }
        std::random_device rd;
        uint64_t timeTicks = static_cast<uint64_t>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count()
        );
        uint32_t mixed = static_cast<uint32_t>(timeTicks ^ (timeTicks >> 32)) ^
                         (static_cast<uint32_t>(rd()) * 2654435761u) ^
                         (++investigationCounter * 0x9E3779B9u);
        return (mixed != 0u) ? mixed : 0x5A17C3D1u;
    }

    bool selectRoomAndSpawn(const TwentyFirstStreet& world, SpawnValidationResult& outSpawn) {
        const auto& rooms = roomRegistry.getRooms();
        if (rooms.empty()) return false;

        const SceneGeometryBuffer& geom = world.getGeometry();
        const street21::LocationConfig& cfg = world.getConfig();

        lastSpawnableRoomCount = 0;
        if (investigationConfig.overrideRoom) {
            const int forcedId = static_cast<int>(investigationConfig.forcedRoom);
            if (forcedId >= 0 && forcedId < 7) {
                const RoomBounds* forced = roomRegistry.findRoom(investigationConfig.forcedRoom);
                if (forced && roomRegistry.findValidSpawnInRoom(*forced, geom, cfg, rng, outSpawn)) {
                    previousFavouriteRoomId = static_cast<int>(outSpawn.roomId);
                    lastSpawnableRoomCount = 1;
                    return true;
                }
            }
        }

        // Build the complete set of rooms that can actually host a valid spawn.
        // The old implementation shuffled rooms and returned the first successful
        // spawn. That made room probability depend on per-room spawn-validation
        // success and silently biased the result toward easy-to-spawn rooms.
        std::vector<SpawnValidationResult> candidates;
        candidates.reserve(7);
        for (const RoomBounds& room : rooms) {
            const int id = static_cast<int>(room.id);
            if (id < 0 || id >= 7) continue; // hallway and foyer are roam areas, not favourite rooms
            SpawnValidationResult candidate;
            if (roomRegistry.findValidSpawnInRoom(room, geom, cfg, rng, candidate))
                candidates.push_back(std::move(candidate));
        }
        lastSpawnableRoomCount = static_cast<int>(candidates.size());
        const size_t selected = chooseUniformSpawnableRoom(candidates, previousFavouriteRoomId, rng);
        if (selected == static_cast<size_t>(-1)) return false;
        outSpawn = candidates[selected];
        previousFavouriteRoomId = static_cast<int>(outSpawn.roomId);
        return true;
    }

    void choosePhysicalWanderTarget(const FirstPersonController* player = nullptr) {
        if (!activeGhost.wandering) return;
        const auto& rooms = roomRegistry.getRooms();
        if (rooms.empty()) return;

        // The ghost favours its assigned room, but can roam elsewhere.
        // Hallway/foyer are valid indoor roam areas; no outdoor region is registered.
        size_t selected = 0;
        std::uniform_real_distribution<float> preference(0.0f, 1.0f);
        if (activeGhost.profile.type == GhostType::Mimic && mimicMovementStyle == GhostType::Stalker && player && preference(rng) < 0.62f) {
            float best = 1.0e30f;
            for (size_t i = 0; i < rooms.size(); ++i) {
                float cx=(rooms[i].minX+rooms[i].maxX)*0.5f;
                float cz=(rooms[i].minZ+rooms[i].maxZ)*0.5f;
                float dx=cx-player->position.x, dz=cz-player->position.z;
                float d=dx*dx+dz*dz;
                if(d<best){best=d;selected=i;}
            }
        } else if (activeGhost.profile.type == GhostType::Mimic && mimicMovementStyle == GhostType::Poltergeist) {
            std::uniform_int_distribution<size_t> roomPick(0, rooms.size() - 1);
            selected = roomPick(rng);
        } else if (activeGhost.profile.type == GhostType::Stalker && player && preference(rng) < 0.62f) {
            float best = 1.0e30f;
            for (size_t i = 0; i < rooms.size(); ++i) {
                float cx=(rooms[i].minX+rooms[i].maxX)*0.5f;
                float cz=(rooms[i].minZ+rooms[i].maxZ)*0.5f;
                float dx=cx-player->position.x, dz=cz-player->position.z;
                float d=dx*dx+dz*dz;
                if(d<best){best=d;selected=i;}
            }
        } else if (activeGhost.profile.type == GhostType::Warden && preference(rng) < 0.78f) {
            for (size_t i=0;i<rooms.size();++i) if(rooms[i].id==activeGhost.assignedRoomId){selected=i;break;}
        } else if (preference(rng) < 0.58f) {
            for (size_t i = 0; i < rooms.size(); ++i) {
                if (rooms[i].id == activeGhost.assignedRoomId) { selected = i; break; }
            }
        } else {
            std::uniform_int_distribution<size_t> roomPick(0, rooms.size() - 1);
            selected = roomPick(rng);
        }
        const RoomBounds& room = rooms[selected];
        const float margin = 0.58f;
        const float loX = room.minX + margin;
        const float hiX = room.maxX - margin;
        const float loZ = room.minZ + margin;
        const float hiZ = room.maxZ - margin;
        if (hiX <= loX || hiZ <= loZ) return;

        std::uniform_real_distribution<float> xPick(loX, hiX);
        std::uniform_real_distribution<float> zPick(loZ, hiZ);
        activeGhost.wanderTarget = Vec3(xPick(rng), room.floorY + room.spawnHeightOffset, zPick(rng));
        std::uniform_real_distribution<float> pausePick(2.0f, 5.5f);
        activeGhost.wanderPauseTimer = pausePick(rng);
    }

    void updatePhysicalGhost(float dt, const FirstPersonController& player) {
        if (!activeGhost.wandering || dt <= 0.0f) return;

        Vec3 delta = activeGhost.wanderTarget - activeGhost.physicalPosition;
        float distance = delta.length();
        if (distance < 0.22f) {
            activeGhost.wanderPauseTimer -= dt;
            if (activeGhost.wanderPauseTimer <= 0.0f) choosePhysicalWanderTarget(&player);
            return;
        }

        float speed = 0.48f;
        switch(activeGhost.profile.type) {
            case GhostType::Mimic:
                speed = (mimicMovementStyle == GhostType::Poltergeist) ? 0.76f :
                        (mimicMovementStyle == GhostType::Stalker) ? 0.56f : 0.30f;
                break;
            case GhostType::Poltergeist: speed=0.82f; break;
            case GhostType::Residual: speed=0.30f; break;
            case GhostType::Hollow: speed=0.22f; break;
            case GhostType::Stalker: speed=0.58f; break;
            case GhostType::Warden: speed=0.36f; break;
            default: break;
        }
        const float step = std::min(distance, speed * dt);
        activeGhost.physicalPosition = activeGhost.physicalPosition + delta.normalized() * step;
        // Hard safety boundary: the ghost cannot leave the house footprint.
        const auto& cfg = activeWorldConfig;
        activeGhost.physicalPosition.x = clampf(activeGhost.physicalPosition.x,
            cfg.houseMinX + cfg.wallThickness + 0.20f,
            cfg.houseMaxX - cfg.wallThickness - 0.20f);
        activeGhost.physicalPosition.z = clampf(activeGhost.physicalPosition.z,
            cfg.houseMinZ + cfg.wallThickness + 0.20f,
            cfg.houseMaxZ - cfg.wallThickness - 0.20f);
    }

    int findPhysicalRoomIndex(const Vec3& position) const {
        const auto& cfg=activeWorldConfig;
        bool inside=position.x>=cfg.houseMinX && position.x<=cfg.houseMaxX &&
                    position.z>=cfg.houseMinZ && position.z<=cfg.houseMaxZ;
        return roomRegistry.findRoomIndexAt(position, inside);
    }

public:
    GhostInvestigationConfig& config() { return investigationConfig; }
    const GhostInvestigationConfig& getConfig() const { return investigationConfig; }

    bool startInvestigation(
        const TwentyFirstStreet& world,
        EMFReader* emfReader = nullptr,
        IRThermometer* irThermometer = nullptr
    ) {
        roomRegistry.buildFromConfig(world.getConfig());
        activeWorldConfig = world.getConfig();
        uint32_t seed = createSeed();
        rng.seed(seed);

        GhostType chosenType = GhostType::Residual;
        if (investigationConfig.overrideGhostType) {
            chosenType = investigationConfig.forcedGhostType;
        } else {
            std::uniform_int_distribution<int> typeDist(0, static_cast<int>(GhostType::Count) - 1);
            chosenType = static_cast<GhostType>(typeDist(rng));
        }

        float chosenPower = 0.5f;
        if (investigationConfig.overrideGhostPower) {
            chosenPower = clampf(investigationConfig.forcedGhostPower, 0.0f, 1.0f);
        } else {
            std::uniform_real_distribution<float> powerDist(0.18f, 0.98f);
            chosenPower = powerDist(rng);
        }

        SpawnValidationResult spawnRes;
        if (!selectRoomAndSpawn(world, spawnRes)) {
            activeGhost.active = false;
            return false;
        }

        activeGhost.active = true;
        activeGhost.investigationSeed = seed;
        activeGhost.profile = buildProfileForType(chosenType, chosenPower);
        if (chosenType == GhostType::Mimic) {
            const GhostType styles[] = {GhostType::Residual, GhostType::Poltergeist, GhostType::Stalker};
            std::uniform_int_distribution<int> stylePick(0, 2);
            mimicMovementStyle = styles[stylePick(rng)];
        }
        activeGhost.assignedRoomId = spawnRes.roomId;
        activeGhost.assignedRoomName = spawnRes.roomName;
        activeGhost.spawnPosition = spawnRes.position;
        activeGhost.favouriteLocationPosition = spawnRes.position;
        activeGhost.physicalPosition = spawnRes.position;
        activeGhost.wanderTarget = spawnRes.position;
        activeGhost.wandering = true;
        activeGhost.wanderPauseTimer = 3.0f;
        activeGhost.spawnValidationAttempts = spawnRes.candidateAttempts;
        activeGhost.spawnableRoomCount = lastSpawnableRoomCount;

        const RoomBounds* favouriteRoom = roomRegistry.findRoom(spawnRes.roomId);
        if (favouriteRoom == nullptr) {
            activeGhost.active = false;
            return false;
        }

        playerWasInFavouriteRoom = false;
        favouriteRoomDiscovered = false;
        favouriteRoomEntrySpikeCooldown = 0.0f;

        scheduler.initialize(activeGhost.profile, rng);
        emfActivity.initialize(activeGhost.profile, activeGhost.favouriteLocationPosition);
        emfActivity.setFavouriteRoomBounds(
            favouriteRoom->minX, favouriteRoom->maxX,
            favouriteRoom->minZ, favouriteRoom->maxZ
        );
        tempActivity.initialize(activeGhost.profile, activeGhost.favouriteLocationPosition);
        for (size_t roomIndex = 0; roomIndex < roomRegistry.getRooms().size() && roomIndex < 9; ++roomIndex) {
            tempActivity.setRoomDefinition(roomIndex, roomRegistry.getRooms()[roomIndex]);
        }

        if (emfReader != nullptr) {
            emfReader->getTestFieldSource().enabled = false;
            emfReader->setSignalProvider(&emfActivity);
        }
        if (irThermometer != nullptr) {
            tempActivity.syncToThermometer(irThermometer->getSensorMutable());
        }
        return true;
    }

    bool resetInvestigation(
        const TwentyFirstStreet& world,
        EMFReader* emfReader = nullptr,
        IRThermometer* irThermometer = nullptr
    ) {
        return startInvestigation(world, emfReader, irThermometer);
    }

    void cycleForcedGhostType(const TwentyFirstStreet& world, EMFReader* emfReader = nullptr, IRThermometer* irThermometer = nullptr) {
        if (!investigationConfig.overrideGhostType) {
            investigationConfig.overrideGhostType = true;
            investigationConfig.forcedGhostType = GhostType::Residual;
        } else {
            int next = (static_cast<int>(investigationConfig.forcedGhostType) + 1) % static_cast<int>(GhostType::Count);
            investigationConfig.forcedGhostType = static_cast<GhostType>(next);
        }
        startInvestigation(world, emfReader, irThermometer);
    }

    void cycleForcedRoom(const TwentyFirstStreet& world, EMFReader* emfReader = nullptr, IRThermometer* irThermometer = nullptr) {
        if (!investigationConfig.overrideRoom) {
            investigationConfig.overrideRoom = true;
            investigationConfig.forcedRoom = HouseRoomID::LivingRoom;
        } else {
            int next = (static_cast<int>(investigationConfig.forcedRoom) + 1) % 7;
            investigationConfig.forcedRoom = static_cast<HouseRoomID>(next);
        }
        startInvestigation(world, emfReader, irThermometer);
    }

    void clearDeveloperOverrides(const TwentyFirstStreet& world, EMFReader* emfReader = nullptr, IRThermometer* irThermometer = nullptr) {
        investigationConfig.overrideGhostType = false;
        investigationConfig.overrideGhostPower = false;
        investigationConfig.overrideRoom = false;
        investigationConfig.useDeterministicSeed = false;
        startInvestigation(world, emfReader, irThermometer);
    }

    void triggerDebugSurge() {
        if (!activeGhost.active) return;
        scheduler.forceState(GhostActivityState::Surge, rng);
        emfActivity.triggerImmediateSpike(GhostActivityState::Surge, rng);
    }

    void update(float dt, const FirstPersonController& player, IRThermometer* irThermometer = nullptr) {
        if (!activeGhost.active || dt <= 0.0f) return;

        updatePhysicalGhost(dt, player);
        emfActivity.setSourcePosition(activeGhost.physicalPosition);

        scheduler.update(dt, rng);
        GhostActivityState currentState = scheduler.getState();
        bool justChanged = scheduler.didJustTransition();

        // Favourite Room clues are tied to the assigned room, not the ghost's
        // wandering position. Entering that room produces an immediate EMF event.
        const RoomBounds* favouriteRoom = roomRegistry.findRoom(activeGhost.assignedRoomId);
        bool playerInsideFavouriteRoom = false;
        int favouriteRoomIndex = -1;
        if (favouriteRoom != nullptr) {
            playerInsideFavouriteRoom =
                player.position.x >= favouriteRoom->minX && player.position.x <= favouriteRoom->maxX &&
                player.position.z >= favouriteRoom->minZ && player.position.z <= favouriteRoom->maxZ;
            const auto& rooms = roomRegistry.getRooms();
            for (size_t i = 0; i < rooms.size(); ++i) {
                if (rooms[i].id == activeGhost.assignedRoomId) {
                    favouriteRoomIndex = static_cast<int>(i);
                    break;
                }
            }
        }

        if (favouriteRoomEntrySpikeCooldown > 0.0f) {
            favouriteRoomEntrySpikeCooldown = std::max(0.0f, favouriteRoomEntrySpikeCooldown - dt);
        }

        const bool ghostInsideFavouriteRoom = favouriteRoom &&
            activeGhost.physicalPosition.x >= favouriteRoom->minX && activeGhost.physicalPosition.x <= favouriteRoom->maxX &&
            activeGhost.physicalPosition.z >= favouriteRoom->minZ && activeGhost.physicalPosition.z <= favouriteRoom->maxZ;
        if (playerInsideFavouriteRoom && !playerWasInFavouriteRoom) {
            favouriteRoomDiscovered = true;
            if (ghostInsideFavouriteRoom && favouriteRoomEntrySpikeCooldown <= 0.0f) {
                // The event belongs to the ghost's real position, never the player's position.
                emfActivity.triggerSpikeAt(currentState, rng, activeGhost.physicalPosition);
                favouriteRoomEntrySpikeCooldown = 10.0f;
            }
        }
        playerWasInFavouriteRoom = playerInsideFavouriteRoom;

        emfActivity.update(dt, currentState, justChanged, rng);

        // Temperature is room-wide in the ghost's CURRENT physical room. The
        // Favourite Room remains a separate investigation clue and is not a lock.
        const int temperatureRoomIndex = findPhysicalRoomIndex(activeGhost.physicalPosition);
        tempActivity.update(dt, currentState, justChanged, rng, temperatureRoomIndex);
        if (irThermometer != nullptr) {
            tempActivity.syncToThermometer(irThermometer->getSensorMutable());
        }
    }

    bool isActive() const { return activeGhost.active; }
    const ActiveGhostEntity& getActiveGhost() const { return activeGhost; }
    const IParanormalSignalProvider* getEMFProvider() const {
        return activeGhost.active ? static_cast<const IParanormalSignalProvider*>(&emfActivity) : nullptr;
    }
    const GhostEMFActivity& getEMFActivity() const { return emfActivity; }
    const GhostTemperatureActivity& getTemperatureActivity() const { return tempActivity; }
    const GhostActivityScheduler& getScheduler() const { return scheduler; }
    const HouseRoomRegistry& getRoomRegistry() const { return roomRegistry; }
    const street21::LocationConfig& getWorldConfig() const { return activeWorldConfig; }

    void toggleDebugOverlay() { debugOverlayVisible = !debugOverlayVisible; }
    void setDebugOverlayVisible(bool visible) { debugOverlayVisible = visible; }
    bool isDebugOverlayVisible() const { return debugOverlayVisible; }
};

} // namespace paranormal

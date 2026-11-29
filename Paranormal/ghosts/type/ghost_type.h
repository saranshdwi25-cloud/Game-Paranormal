#pragma once
#include <cstdint>

namespace paranormal {

enum class GhostType : uint8_t {
    Residual = 0,
    Poltergeist = 1,
    Wraith = 2,
    Hollow = 3,
    Stalker = 4,
    Warden = 5,
    Mimic = 6,
    Count = 7
};

enum class GhostActivityState : uint8_t {
    Dormant = 0,
    Passive = 1,
    Active = 2,
    Surge = 3,
    Cooldown = 4
};

inline const char* ghostTypeToString(GhostType type) {
    switch (type) {
        case GhostType::Residual:    return "RESIDUAL";
        case GhostType::Poltergeist: return "POLTERGEIST";
        case GhostType::Wraith:      return "WRAITH";
        case GhostType::Hollow:      return "HOLLOW";
        case GhostType::Stalker:     return "STALKER";
        case GhostType::Warden:      return "WARDEN";
        case GhostType::Mimic:       return "MIMIC";
        default:                     return "UNKNOWN";
    }
}

inline const char* ghostActivityStateToString(GhostActivityState state) {
    switch (state) {
        case GhostActivityState::Dormant:  return "DORMANT";
        case GhostActivityState::Passive:  return "PASSIVE";
        case GhostActivityState::Active:   return "ACTIVE";
        case GhostActivityState::Surge:    return "SURGE";
        case GhostActivityState::Cooldown: return "COOLDOWN";
        default:                           return "UNKNOWN";
    }
}

} // namespace paranormal

#pragma once
#include <vector>
#include <random>
#include <cstddef>

namespace paranormal {
struct RoomSelectionCandidate {
    bool valid = false;
    int roomId = -1;
};

// Select uniformly from already validated spawn candidates, avoiding the
// previous room when another valid room is available.
template <typename Candidate>
inline size_t chooseUniformSpawnableRoom(
    const std::vector<Candidate>& candidates,
    int previousRoomId,
    std::mt19937& rng
) {
    if (candidates.empty()) return static_cast<size_t>(-1);
    std::vector<size_t> eligible;
    eligible.reserve(candidates.size());
    for (size_t i=0;i<candidates.size();++i) {
        if (candidates[i].valid &&
            (static_cast<int>(candidates[i].roomId)!=previousRoomId || candidates.size()==1))
            eligible.push_back(i);
    }
    if (eligible.empty()) {
        for(size_t i=0;i<candidates.size();++i)
            if(candidates[i].valid) eligible.push_back(i);
    }
    if(eligible.empty()) return static_cast<size_t>(-1);
    std::uniform_int_distribution<size_t> pick(0,eligible.size()-1);
    return eligible[pick(rng)];
}
}

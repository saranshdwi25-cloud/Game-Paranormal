#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include "../../../graphics/math3d.h"
#include "../scene_geometry.h"

namespace street21 {

class SpatialGrid2D {
public:
    static constexpr float WORLD_MIN = -56.0f;
    static constexpr float WORLD_MAX =  56.0f;
    static constexpr float CELL_SIZE =   2.0f;
    static constexpr int   GRID_DIM  =  56; // 112m / 2m = 56x56 cells (3,136 cells)

private:
    std::vector<int> cellEntries[GRID_DIM * GRID_DIM];
    mutable uint32_t queryStamp[512];
    mutable uint32_t currentStamp = 1;
    std::vector<int> dynamicColliderIndices;
    bool built = false;

    static int toCell(float coord) {
        int idx = static_cast<int>(std::floor((coord - WORLD_MIN) / CELL_SIZE));
        return std::max(0, std::min(GRID_DIM - 1, idx));
    }

    void insertColliderToCells(int colliderIdx, const ColliderBox2D& box) {
        int cMinX = toCell(box.minX - 0.1f);
        int cMaxX = toCell(box.maxX + 0.1f);
        int cMinZ = toCell(box.minZ - 0.1f);
        int cMaxZ = toCell(box.maxZ + 0.1f);

        for (int cz = cMinZ; cz <= cMaxZ; ++cz) {
            int row = cz * GRID_DIM;
            for (int cx = cMinX; cx <= cMaxX; ++cx) {
                cellEntries[row + cx].push_back(colliderIdx);
            }
        }
    }

    void removeColliderFromAllCells(int colliderIdx) {
        for (int i = 0; i < GRID_DIM * GRID_DIM; ++i) {
            auto& bucket = cellEntries[i];
            for (size_t k = 0; k < bucket.size(); ) {
                if (bucket[k] == colliderIdx) {
                    bucket[k] = bucket.back();
                    bucket.pop_back();
                } else {
                    ++k;
                }
            }
        }
    }

public:
    void build(const std::vector<ColliderBox2D>& colliders) {
        for (int i = 0; i < GRID_DIM * GRID_DIM; ++i) {
            cellEntries[i].clear();
        }
        dynamicColliderIndices.clear();
        for (int i = 0; i < 512; ++i) queryStamp[i] = 0;
        currentStamp = 1;

        for (size_t i = 0; i < colliders.size(); ++i) {
            int idx = static_cast<int>(i);
            insertColliderToCells(idx, colliders[i]);
            if (colliders[i].dynamicDoorIndex >= 0) {
                dynamicColliderIndices.push_back(idx);
            }
        }
        built = true;
    }

    void refreshDynamicCollider(int colliderIdx, const ColliderBox2D& updatedBox) {
        if (!built || colliderIdx < 0) return;
        removeColliderFromAllCells(colliderIdx);
        insertColliderToCells(colliderIdx, updatedBox);
    }

    // Fast spatial circle-vs-AABB resolution for player movement
    uint32_t resolveCircleCollision(
        const std::vector<ColliderBox2D>& colliders,
        Vec3& pos,
        float radius
    ) const {
        if (!built || colliders.empty()) return 0;

        ++currentStamp;
        if (currentStamp == 0) {
            for (int i = 0; i < 512; ++i) queryStamp[i] = 0;
            currentStamp = 1;
        }

        int cMinX = toCell(pos.x - radius - 0.05f);
        int cMaxX = toCell(pos.x + radius + 0.05f);
        int cMinZ = toCell(pos.z - radius - 0.05f);
        int cMaxZ = toCell(pos.z + radius + 0.05f);

        uint32_t tests = 0;
        const float rSq = radius * radius;

        for (int cz = cMinZ; cz <= cMaxZ; ++cz) {
            int row = cz * GRID_DIM;
            for (int cx = cMinX; cx <= cMaxX; ++cx) {
                const auto& bucket = cellEntries[row + cx];
                for (size_t k = 0; k < bucket.size(); ++k) {
                    int idx = bucket[k];
                    if (idx < 512) {
                        if (queryStamp[idx] == currentStamp) continue;
                        queryStamp[idx] = currentStamp;
                    }
                    ++tests;

                    const ColliderBox2D& box = colliders[static_cast<size_t>(idx)];
                    float closestX = clampf(pos.x, box.minX, box.maxX);
                    float closestZ = clampf(pos.z, box.minZ, box.maxZ);

                    float dx = pos.x - closestX;
                    float dz = pos.z - closestZ;
                    float distSq = dx * dx + dz * dz;

                    if (distSq < rSq) {
                        float dist = std::sqrt(distSq);
                        if (dist > 0.00001f) {
                            float overlap = radius - dist;
                            pos.x += (dx / dist) * overlap;
                            pos.z += (dz / dist) * overlap;
                        } else {
                            float penLeft  = std::fabs(pos.x - box.minX);
                            float penRight = std::fabs(box.maxX - pos.x);
                            float penBack  = std::fabs(pos.z - box.minZ);
                            float penFront = std::fabs(box.maxZ - pos.z);
                            float minPen = std::min(std::min(penLeft, penRight), std::min(penBack, penFront));

                            if (minPen == penLeft)       pos.x = box.minX - radius;
                            else if (minPen == penRight) pos.x = box.maxX + radius;
                            else if (minPen == penBack)  pos.z = box.minZ - radius;
                            else                         pos.z = box.maxZ + radius;
                        }
                    }
                }
            }
        }
        return tests;
    }

    // Fast DDA raycast across 2D grid cells for IR Thermometer surface detection
    bool raycastColliders(
        const std::vector<ColliderBox2D>& colliders,
        const Vec3& origin,
        const Vec3& dir,
        float maxDist,
        float& outBestT,
        int& outColliderIdx
    ) const {
        if (!built || colliders.empty()) return false;

        ++currentStamp;
        if (currentStamp == 0) {
            for (int i = 0; i < 512; ++i) queryStamp[i] = 0;
            currentStamp = 1;
        }

        Vec3 endPt = origin + dir * maxDist;
        int cMinX = toCell(std::min(origin.x, endPt.x) - 0.1f);
        int cMaxX = toCell(std::max(origin.x, endPt.x) + 0.1f);
        int cMinZ = toCell(std::min(origin.z, endPt.z) - 0.1f);
        int cMaxZ = toCell(std::max(origin.z, endPt.z) + 0.1f);

        float bestT = maxDist;
        int bestIdx = -1;

        for (int cz = cMinZ; cz <= cMaxZ; ++cz) {
            int row = cz * GRID_DIM;
            for (int cx = cMinX; cx <= cMaxX; ++cx) {
                const auto& bucket = cellEntries[row + cx];
                for (size_t k = 0; k < bucket.size(); ++k) {
                    int idx = bucket[k];
                    if (idx < 512) {
                        if (queryStamp[idx] == currentStamp) continue;
                        queryStamp[idx] = currentStamp;
                    }

                    const ColliderBox2D& c = colliders[static_cast<size_t>(idx)];
                    float tMin = 0.0f;
                    float tMax = bestT;

                    auto slab = [&](float orig, float d, float lo, float hi) -> bool {
                        if (std::fabs(d) < 1e-6f) return (orig >= lo && orig <= hi);
                        float invD = 1.0f / d;
                        float t1 = (lo - orig) * invD;
                        float t2 = (hi - orig) * invD;
                        if (t1 > t2) std::swap(t1, t2);
                        tMin = std::max(tMin, t1);
                        tMax = std::min(tMax, t2);
                        return tMin <= tMax;
                    };

                    if (!slab(origin.x, dir.x, c.minX, c.maxX)) continue;
                    if (!slab(origin.y, dir.y, c.minY, c.maxY)) continue;
                    if (!slab(origin.z, dir.z, c.minZ, c.maxZ)) continue;

                    if (tMin >= 0.05f && tMin < bestT) {
                        bestT = tMin;
                        bestIdx = idx;
                    }
                }
            }
        }

        if (bestIdx >= 0) {
            outBestT = bestT;
            outColliderIdx = bestIdx;
            return true;
        }
        return false;
    }
};

} // namespace street21

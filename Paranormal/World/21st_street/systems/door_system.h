#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include "../../../graphics/math3d.h"
#include "../scene_geometry.h"
#include "spatial_grid.h"

namespace street21 {

enum class DoorState {
    Closed = 0,
    Opening = 1,
    Open = 2,
    Closing = 3,
    Locked = 4
};

struct InteractiveDoor {
    int id = 0;
    std::string label = "Door";
    Vec3 hingePos;
    float width = 1.15f;
    float height = 2.20f;
    float thickness = 0.06f;

    float closedAngle = 0.0f;
    float openAngle = 1.48f;
    float currentAngle = 0.0f;
    float angularSpeed = 2.6f;

    DoorState state = DoorState::Closed;
    bool isLocked = false;
    float interactionRange = 2.45f;

    int dynamicTransformIndex = -1;
    int colliderIndex = -1;

    Vec3 getDoorCenter() const {
        float c = std::cos(currentAngle);
        float s = std::sin(currentAngle);
        float halfW = width * 0.5f;
        return Vec3(
            hingePos.x + halfW * c,
            hingePos.y + height * 0.5f,
            hingePos.z - halfW * s
        );
    }

    Mat4 computeModelMatrix() const {
        Mat4 t = Mat4::translation(hingePos);
        Mat4 r = Mat4::rotationY(currentAngle);
        return multiply(t, r);
    }

    void updateCollider(SceneGeometryBuffer& geom, SpatialGrid2D* grid = nullptr) const {
        if (colliderIndex < 0 || static_cast<size_t>(colliderIndex) >= geom.colliders.size()) return;

        float c = std::cos(currentAngle);
        float s = std::sin(currentAngle);
        float ht = thickness * 0.5f;

        float lx[4] = {0.0f, width, width, 0.0f};
        float lz[4] = {-ht, -ht, ht, ht};

        float minX = 1e9f, maxX = -1e9f;
        float minZ = 1e9f, maxZ = -1e9f;

        for (int i = 0; i < 4; ++i) {
            float wx = hingePos.x + lx[i] * c + lz[i] * s;
            float wz = hingePos.z - lx[i] * s + lz[i] * c;
            minX = std::min(minX, wx);
            maxX = std::max(maxX, wx);
            minZ = std::min(minZ, wz);
            maxZ = std::max(maxZ, wz);
        }

        const float pad = 0.03f;
        ColliderBox2D& col = geom.colliders[static_cast<size_t>(colliderIndex)];
        col.minX = minX - pad;
        col.maxX = maxX + pad;
        col.minZ = minZ - pad;
        col.maxZ = maxZ + pad;
        col.minY = hingePos.y;
        col.maxY = hingePos.y + height;

        if (grid != nullptr) {
            grid->refreshDynamicCollider(colliderIndex, col);
        }
    }
};

class DoorSystem {
private:
    std::vector<InteractiveDoor> doors;

public:
    void clear() {
        doors.clear();
    }

    int registerDoor(
        const std::string& label,
        const Vec3& hingePos,
        float width,
        float height,
        float thickness,
        float closedAngle,
        float openAngle,
        bool startOpen,
        bool locked,
        int dynamicTransformIndex,
        int colliderIndex
    ) {
        InteractiveDoor d;
        d.id = static_cast<int>(doors.size());
        d.label = label;
        d.hingePos = hingePos;
        d.width = width;
        d.height = height;
        d.thickness = thickness;
        d.closedAngle = closedAngle;
        d.openAngle = openAngle;
        d.isLocked = locked;
        d.dynamicTransformIndex = dynamicTransformIndex;
        d.colliderIndex = colliderIndex;

        if (locked) {
            d.state = DoorState::Locked;
            d.currentAngle = closedAngle;
        } else if (startOpen) {
            d.state = DoorState::Open;
            d.currentAngle = openAngle;
        } else {
            d.state = DoorState::Closed;
            d.currentAngle = closedAngle;
        }

        doors.push_back(d);
        return d.id;
    }

    size_t getDoorCount() const { return doors.size(); }

    InteractiveDoor* getDoor(int id) {
        if (id < 0 || static_cast<size_t>(id) >= doors.size()) return nullptr;
        return &doors[static_cast<size_t>(id)];
    }

    const InteractiveDoor* getDoor(int id) const {
        if (id < 0 || static_cast<size_t>(id) >= doors.size()) return nullptr;
        return &doors[static_cast<size_t>(id)];
    }

    const char* getPromptText(int id) const {
        const InteractiveDoor* d = getDoor(id);
        if (!d) return "";
        if (d->isLocked || d->state == DoorState::Locked) return "LOCKED";
        if (d->state == DoorState::Open || d->state == DoorState::Opening) return "CLOSE DOOR";
        return "OPEN DOOR";
    }

    bool toggleDoor(int id) {
        InteractiveDoor* d = getDoor(id);
        if (!d) return false;
        if (d->isLocked || d->state == DoorState::Locked) {
            return false;
        }

        if (d->state == DoorState::Closed || d->state == DoorState::Closing) {
            d->state = DoorState::Opening;
            return true;
        } else if (d->state == DoorState::Open || d->state == DoorState::Opening) {
            d->state = DoorState::Closing;
            return true;
        }
        return false;
    }

    void setDoorLocked(int id, bool locked) {
        InteractiveDoor* d = getDoor(id);
        if (!d) return;
        d->isLocked = locked;
        if (locked) {
            d->state = DoorState::Locked;
            d->currentAngle = d->closedAngle;
        } else if (d->state == DoorState::Locked) {
            d->state = DoorState::Closed;
        }
    }

    void syncAllTransformsAndColliders(std::vector<Mat4>& dynamicTransforms, SceneGeometryBuffer& geom, SpatialGrid2D* grid = nullptr) const {
        for (size_t i = 0; i < doors.size(); ++i) {
            const InteractiveDoor& d = doors[i];
            if (d.dynamicTransformIndex >= 0 &&
                static_cast<size_t>(d.dynamicTransformIndex) < dynamicTransforms.size()) {
                dynamicTransforms[static_cast<size_t>(d.dynamicTransformIndex)] = d.computeModelMatrix();
            }
            d.updateCollider(geom, grid);
        }
    }

    bool update(float dt, std::vector<Mat4>& dynamicTransforms, SceneGeometryBuffer& geom, SpatialGrid2D* grid = nullptr,
                const Vec3* playerPosition = nullptr) {
        bool anyMoved = false;
        for (size_t i = 0; i < doors.size(); ++i) {
            InteractiveDoor& d = doors[i];
            bool moved = false;

            if (d.state == DoorState::Opening) {
                float dir = (d.openAngle >= d.closedAngle) ? 1.0f : -1.0f;
                d.currentAngle += dir * d.angularSpeed * dt;
                if ((dir > 0.0f && d.currentAngle >= d.openAngle) ||
                    (dir < 0.0f && d.currentAngle <= d.openAngle)) {
                    d.currentAngle = d.openAngle;
                    d.state = DoorState::Open;
                }
                moved = true;
            } else if (d.state == DoorState::Closing) {
                float dir = (d.closedAngle >= d.openAngle) ? 1.0f : -1.0f;
                float proposedAngle = d.currentAngle + dir * d.angularSpeed * dt;
                // Never let a closing door push the player through a neighbouring wall.
                // Pause the door while the player's capsule overlaps its swept panel.
                bool blocksPlayer = false;
                if (playerPosition && playerPosition->y >= d.hingePos.y - 0.2f &&
                    playerPosition->y <= d.hingePos.y + d.height + 0.2f) {
                    const float c=std::cos(proposedAngle), sn=std::sin(proposedAngle), ht=d.thickness*0.5f;
                    const float lx[4]={0.0f,d.width,d.width,0.0f};
                    const float lz[4]={-ht,-ht,ht,ht};
                    float mnX=1e9f,mxX=-1e9f,mnZ=1e9f,mxZ=-1e9f;
                    for(int k=0;k<4;++k){
                        float x=d.hingePos.x+lx[k]*c+lz[k]*sn;
                        float z=d.hingePos.z-lx[k]*sn+lz[k]*c;
                        mnX=std::min(mnX,x);mxX=std::max(mxX,x);mnZ=std::min(mnZ,z);mxZ=std::max(mxZ,z);
                    }
                    float qx=std::max(mnX,std::min(playerPosition->x,mxX));
                    float qz=std::max(mnZ,std::min(playerPosition->z,mxZ));
                    float dx=playerPosition->x-qx,dz=playerPosition->z-qz;
                    blocksPlayer=(dx*dx+dz*dz)<(0.48f*0.48f);
                }
                if (blocksPlayer) continue;
                d.currentAngle = proposedAngle;
                if ((dir > 0.0f && d.currentAngle >= d.closedAngle) ||
                    (dir < 0.0f && d.currentAngle <= d.closedAngle)) {
                    d.currentAngle = d.closedAngle;
                    d.state = DoorState::Closed;
                }
                moved = true;
            }

            if (moved) {
                anyMoved = true;
                if (d.dynamicTransformIndex >= 0 &&
                    static_cast<size_t>(d.dynamicTransformIndex) < dynamicTransforms.size()) {
                    dynamicTransforms[static_cast<size_t>(d.dynamicTransformIndex)] = d.computeModelMatrix();
                }
                d.updateCollider(geom, grid);
            }
        }
        return anyMoved;
    }
};

} // namespace street21

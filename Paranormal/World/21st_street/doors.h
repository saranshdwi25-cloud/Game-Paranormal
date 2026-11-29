#pragma once
#include <vector>
#include "location_config.h"
#include "scene_builder.h"
#include "systems/door_system.h"

namespace street21 {

// Builds static door frames + dynamic hinged door slabs (each door has its own dynamic transform & live AABB collider)
class DoorsBuilder {
private:
    static void buildHingedDoorX(
        SceneGeometryBuffer& buf,
        std::vector<Mat4>& dynamicTransforms,
        DoorSystem& doorSys,
        const std::string& label,
        float hingeX, float floorY, float wallZ,
        float width, float height,
        float closedAngle, float openAngle,
        bool startOpen, bool locked
    ) {
        const float thick = 0.06f;

        // Static timber door frame around opening [hingeX .. hingeX + width]
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        SceneBuilder::appendBox(buf, hingeX - 0.025f, floorY + height * 0.5f, wallZ, 0.025f, height * 0.5f, 0.13f, 1.5f);
        SceneBuilder::appendBox(buf, hingeX + width + 0.025f, floorY + height * 0.5f, wallZ, 0.025f, height * 0.5f, 0.13f, 1.5f);
        SceneBuilder::appendBox(buf, hingeX + width * 0.5f, floorY + height + 0.025f, wallZ, width * 0.5f + 0.05f, 0.025f, 0.13f, 1.5f);
        SceneBuilder::endBatch(buf);

        // Dynamic transform slot
        int tIdx = static_cast<int>(dynamicTransforms.size());
        dynamicTransforms.push_back(Mat4::identity());

        // Dynamic door slab (local origin at hinge: X in [0..width], Y in [0..height], Z in [-thick/2..+thick/2])
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true, tIdx);
        SceneBuilder::appendBox(buf, width * 0.5f, height * 0.5f, 0.0f, width * 0.5f - 0.01f, height * 0.5f - 0.01f, thick * 0.5f, 1.2f);
        // Raised decorative door panels
        SceneBuilder::appendBox(buf, width * 0.5f, height * 0.70f,  thick * 0.5f + 0.008f, width * 0.32f, height * 0.18f, 0.008f, 1.5f);
        SceneBuilder::appendBox(buf, width * 0.5f, height * 0.28f,  thick * 0.5f + 0.008f, width * 0.32f, height * 0.18f, 0.008f, 1.5f);
        SceneBuilder::appendBox(buf, width * 0.5f, height * 0.70f, -thick * 0.5f - 0.008f, width * 0.32f, height * 0.18f, 0.008f, 1.5f);
        SceneBuilder::appendBox(buf, width * 0.5f, height * 0.28f, -thick * 0.5f - 0.008f, width * 0.32f, height * 0.18f, 0.008f, 1.5f);
        SceneBuilder::endBatch(buf);

        // Dynamic metallic door handle & hinges
        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, false, tIdx);
        SceneBuilder::appendBox(buf, width - 0.11f, 1.02f,  thick * 0.5f + 0.03f, 0.055f, 0.018f, 0.03f, 3.0f);
        SceneBuilder::appendBox(buf, width - 0.11f, 1.02f, -thick * 0.5f - 0.03f, 0.055f, 0.018f, 0.03f, 3.0f);
        SceneBuilder::appendBox(buf, 0.01f, 0.35f, 0.0f, 0.015f, 0.045f, thick * 0.65f, 3.0f);
        SceneBuilder::appendBox(buf, 0.01f, height - 0.35f, 0.0f, 0.015f, 0.045f, thick * 0.65f, 3.0f);
        SceneBuilder::endBatch(buf);

        int doorId = static_cast<int>(doorSys.getDoorCount());
        int colIdx = SceneBuilder::addCollider(buf, hingeX, hingeX + width, wallZ - 0.05f, wallZ + 0.05f, floorY, floorY + height, doorId);

        doorSys.registerDoor(
            label,
            Vec3(hingeX, floorY, wallZ),
            width, height, thick,
            closedAngle, openAngle,
            startOpen, locked,
            tIdx, colIdx
        );
    }

    static void buildHingedDoorZ(
        SceneGeometryBuffer& buf,
        std::vector<Mat4>& dynamicTransforms,
        DoorSystem& doorSys,
        const std::string& label,
        float wallX, float floorY, float hingeZ,
        float width, float height,
        float closedAngle, float openAngle,
        bool startOpen, bool locked
    ) {
        const float thick = 0.06f;

        // Static timber door frame along Z opening [hingeZ .. hingeZ + width]
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        SceneBuilder::appendBox(buf, wallX, floorY + height * 0.5f, hingeZ - 0.025f, 0.10f, height * 0.5f, 0.025f, 1.5f);
        SceneBuilder::appendBox(buf, wallX, floorY + height * 0.5f, hingeZ + width + 0.025f, 0.10f, height * 0.5f, 0.025f, 1.5f);
        SceneBuilder::appendBox(buf, wallX, floorY + height + 0.025f, hingeZ + width * 0.5f, 0.10f, 0.025f, width * 0.5f + 0.05f, 1.5f);
        SceneBuilder::endBatch(buf);

        int tIdx = static_cast<int>(dynamicTransforms.size());
        dynamicTransforms.push_back(Mat4::identity());

        // Dynamic door slab (local +X extends along door width; closedAngle = -PI/2 aligns along +Z)
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true, tIdx);
        SceneBuilder::appendBox(buf, width * 0.5f, height * 0.5f, 0.0f, width * 0.5f - 0.01f, height * 0.5f - 0.01f, thick * 0.5f, 1.2f);
        SceneBuilder::appendBox(buf, width * 0.5f, height * 0.70f,  thick * 0.5f + 0.008f, width * 0.32f, height * 0.18f, 0.008f, 1.5f);
        SceneBuilder::appendBox(buf, width * 0.5f, height * 0.28f,  thick * 0.5f + 0.008f, width * 0.32f, height * 0.18f, 0.008f, 1.5f);
        SceneBuilder::appendBox(buf, width * 0.5f, height * 0.70f, -thick * 0.5f - 0.008f, width * 0.32f, height * 0.18f, 0.008f, 1.5f);
        SceneBuilder::appendBox(buf, width * 0.5f, height * 0.28f, -thick * 0.5f - 0.008f, width * 0.32f, height * 0.18f, 0.008f, 1.5f);
        SceneBuilder::endBatch(buf);

        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, false, tIdx);
        SceneBuilder::appendBox(buf, width - 0.11f, 1.02f,  thick * 0.5f + 0.03f, 0.055f, 0.018f, 0.03f, 3.0f);
        SceneBuilder::appendBox(buf, width - 0.11f, 1.02f, -thick * 0.5f - 0.03f, 0.055f, 0.018f, 0.03f, 3.0f);
        SceneBuilder::endBatch(buf);

        int doorId = static_cast<int>(doorSys.getDoorCount());
        int colIdx = SceneBuilder::addCollider(buf, wallX - 0.05f, wallX + 0.05f, hingeZ, hingeZ + width, floorY, floorY + height, doorId);

        doorSys.registerDoor(
            label,
            Vec3(wallX, floorY, hingeZ),
            width, height, thick,
            closedAngle, openAngle,
            startOpen, locked,
            tIdx, colIdx
        );
    }

public:
    static void build(
        SceneGeometryBuffer& buf,
        std::vector<Mat4>& dynamicTransforms,
        DoorSystem& doorSys,
        const LocationConfig& cfg
    ) {
        const float fy = cfg.floorTopY;
        const float halfPi = 1.57079632679f;

        // 0. Main Front Entrance Door (Z = +7.5, X in [-0.65, +0.65], starts slightly ajar so entrance is inviting)
        buildHingedDoorX(
            buf, dynamicTransforms, doorSys,
            "Front Door",
            -0.65f, fy, cfg.frontDoorZ,
            1.30f, cfg.frontDoorHeight,
            0.0f, 1.48f,
            true, false
        );

        // 1. Living Room Door (X = -2.0, Z in [+5.25, +6.40], swings inward into Living Room)
        buildHingedDoorZ(
            buf, dynamicTransforms, doorSys,
            "Living Room Door",
            -2.0f, fy, 5.25f,
            1.15f, 2.18f,
            -halfPi, -halfPi - 1.42f,
            false, false
        );

        // 2. Dining Room Door (X = +2.0, Z in [+5.25, +6.40], swings inward into Dining Room)
        buildHingedDoorZ(
            buf, dynamicTransforms, doorSys,
            "Dining Room Door",
            2.0f, fy, 5.25f,
            1.15f, 2.18f,
            -halfPi, -halfPi + 1.42f,
            false, false
        );

        // 3. Study / Office Door (X = -2.0, Z in [-1.92, -0.77], swings inward into Study)
        buildHingedDoorZ(
            buf, dynamicTransforms, doorSys,
            "Study Door",
            -2.0f, fy, -1.92f,
            1.15f, 2.18f,
            -halfPi, -halfPi - 1.42f,
            false, false
        );

        // 4. Guest Bedroom Door (X = -2.0, Z in [-5.92, -4.77], swings inward into Bedroom)
        buildHingedDoorZ(
            buf, dynamicTransforms, doorSys,
            "Bedroom Door",
            -2.0f, fy, -5.92f,
            1.15f, 2.18f,
            -halfPi, -halfPi - 1.42f,
            false, false
        );

        // 5. Bathroom Door (X = +2.0, Z in [-5.92, -4.77], swings inward into Bathroom)
        buildHingedDoorZ(
            buf, dynamicTransforms, doorSys,
            "Bathroom Door",
            2.0f, fy, -5.92f,
            1.15f, 2.18f,
            -halfPi, -halfPi + 1.42f,
            false, false
        );

        // 6. Laundry & Utility Room Door (Z = -3.20, X in [+6.85, +8.00], swings North into Laundry Room)
        buildHingedDoorX(
            buf, dynamicTransforms, doorSys,
            "Utility Room Door",
            6.85f, fy, -3.20f,
            1.15f, 2.18f,
            0.0f, 1.42f,
            false, false
        );

        doorSys.syncAllTransformsAndColliders(dynamicTransforms, buf);
    }
};

} // namespace street21

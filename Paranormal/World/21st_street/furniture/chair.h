#pragma once
#include "../scene_builder.h"

namespace street21 {

class ChairBuilder {
private:
    // Local-space dining chair mesh centered at (0,0,0) with backrest at -Z (facing = 0)
    static void buildLocalChairMesh(SceneGeometryBuffer& localBuf) {
        const float hs = 0.21f;
        const float seatY = 0.45f;
        const float lo = hs - 0.03f;
        const float backTopY = seatY + 0.46f;

        // Seat board
        SceneBuilder::appendBox(localBuf, 0.0f, seatY, 0.0f, hs, 0.022f, hs, 2.0f);
        // 4 legs
        SceneBuilder::appendBox(localBuf, -lo, 0.22f, -lo, 0.022f, 0.22f, 0.022f, 2.5f);
        SceneBuilder::appendBox(localBuf,  lo, 0.22f, -lo, 0.022f, 0.22f, 0.022f, 2.5f);
        SceneBuilder::appendBox(localBuf, -lo, 0.22f,  lo, 0.022f, 0.22f, 0.022f, 2.5f);
        SceneBuilder::appendBox(localBuf,  lo, 0.22f,  lo, 0.022f, 0.22f, 0.022f, 2.5f);
        // Backrest posts & slats (at -Z)
        SceneBuilder::appendBox(localBuf, -lo, seatY + 0.23f, -lo, 0.022f, 0.23f, 0.022f, 2.5f);
        SceneBuilder::appendBox(localBuf,  lo, seatY + 0.23f, -lo, 0.022f, 0.23f, 0.022f, 2.5f);
        SceneBuilder::appendBox(localBuf, 0.0f, backTopY - 0.06f, -lo, hs, 0.05f, 0.018f, 2.0f);
        SceneBuilder::appendBox(localBuf, 0.0f, seatY + 0.22f, -lo, hs, 0.04f, 0.018f, 2.0f);
    }

public:
    // Facing: 0 = +Z, 1 = -Z, 2 = +X, 3 = -X
    static void buildDiningChair(
        SceneGeometryBuffer& buf,
        float cx, float floorY, float cz,
        int facing
    ) {
        const float hs = 0.21f;
        const float backTopY = floorY + 0.91f;
        const float pi = 3.14159265359f;

        float yaw = 0.0f;
        if (facing == 1) yaw = pi;
        else if (facing == 2) yaw = pi * 0.5f;
        else if (facing == 3) yaw = -pi * 0.5f;

        Mat4 xform = multiply(Mat4::translation(cx, floorY, cz), Mat4::rotationY(yaw));
        SceneBuilder::addPrototypeInstance(
            buf,
            "proto_dining_chair",
            WorldMaterialType::AgedTimberWood,
            true,
            xform,
            buildLocalChairMesh
        );

        SceneBuilder::addColliderFromCenter(buf, cx, cz, hs + 0.02f, hs + 0.02f, floorY, backTopY);
    }
};

} // namespace street21

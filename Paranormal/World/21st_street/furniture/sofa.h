#pragma once
#include "../scene_builder.h"

namespace street21 {

class SofaBuilder {
public:
    // Builds a multi-part 3-seat upholstered sofa facing +X (or -X) with base frame,
    // 3 individual seat cushions, 3 angled/layered back cushions, and wide armrests.
    static void buildSofaZ(
        SceneGeometryBuffer& buf,
        float cx, float floorY, float cz,
        bool faceEast
    ) {
        const float halfL = 1.15f; // 2.30m total sofa length along Z
        const float halfD = 0.46f; // 0.92m total depth along X
        const float dir = faceEast ? 1.0f : -1.0f;

        // 1. Wooden plinth base & short legs
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        SceneBuilder::appendBox(buf, cx, floorY + 0.08f, cz, halfD - 0.03f, 0.06f, halfL - 0.04f, 1.4f);
        SceneBuilder::appendBox(buf, cx - halfD + 0.08f, floorY + 0.03f, cz - halfL + 0.08f, 0.035f, 0.03f, 0.035f, 2.0f);
        SceneBuilder::appendBox(buf, cx + halfD - 0.08f, floorY + 0.03f, cz - halfL + 0.08f, 0.035f, 0.03f, 0.035f, 2.0f);
        SceneBuilder::appendBox(buf, cx - halfD + 0.08f, floorY + 0.03f, cz + halfL - 0.08f, 0.035f, 0.03f, 0.035f, 2.0f);
        SceneBuilder::appendBox(buf, cx + halfD - 0.08f, floorY + 0.03f, cz + halfL - 0.08f, 0.035f, 0.03f, 0.035f, 2.0f);
        SceneBuilder::endBatch(buf);

        // 2. Upholstered backrest, armrests, 3 seat cushions & 3 back cushions
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, true);
        // Back frame
        float backX = cx - dir * (halfD - 0.11f);
        SceneBuilder::appendBox(buf, backX, floorY + 0.44f, cz, 0.11f, 0.30f, halfL, 1.2f);

        // Left & right wide armrests
        SceneBuilder::appendBox(buf, cx, floorY + 0.32f, cz - halfL + 0.11f, halfD, 0.18f, 0.11f, 1.2f);
        SceneBuilder::appendBox(buf, cx, floorY + 0.32f, cz + halfL - 0.11f, halfD, 0.18f, 0.11f, 1.2f);

        // 3 individual seat cushions + 3 back pillows
        float seatX = cx + dir * 0.08f;
        float pillowX = cx - dir * (halfD - 0.26f);
        for (int i = -1; i <= 1; ++i) {
            float sz = cz + static_cast<float>(i) * 0.68f;
            SceneBuilder::appendBox(buf, seatX, floorY + 0.21f, sz, 0.33f, 0.075f, 0.32f, 1.5f);
            SceneBuilder::appendBox(buf, pillowX, floorY + 0.46f, sz, 0.09f, 0.18f, 0.31f, 1.5f);
        }
        SceneBuilder::endBatch(buf);

        SceneBuilder::addColliderFromCenter(buf, cx, cz, halfD + 0.04f, halfL + 0.04f, floorY, floorY + 0.85f);
    }
};

} // namespace street21

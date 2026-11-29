#pragma once
#include "../scene_builder.h"

namespace street21 {

class BedBuilder {
public:
    // Builds a full double/queen bed with headboard posts, footboard, mattress,
    // two pillows, folded duvet blanket, and flanking bedside nightstands.
    static void buildDoubleBed(
        SceneGeometryBuffer& buf,
        float cx, float floorY, float cz
    ) {
        const float halfW = 0.85f; // 1.70m wide
        const float halfL = 1.05f; // 2.10m long (headboard at minZ = cz - halfL)

        // 1. Timber headboard, footboard, side rails, corner posts & nightstands
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        // Frame rails
        SceneBuilder::appendBox(buf, cx, floorY + 0.18f, cz, halfW, 0.08f, halfL, 1.2f);
        // Headboard (at cz - halfL)
        SceneBuilder::appendBox(buf, cx, floorY + 0.58f, cz - halfL + 0.04f, halfW + 0.04f, 0.48f, 0.04f, 1.2f);
        // Footboard (at cz + halfL)
        SceneBuilder::appendBox(buf, cx, floorY + 0.32f, cz + halfL - 0.04f, halfW + 0.04f, 0.22f, 0.04f, 1.2f);

        // Left & right bedside nightstands
        float nsLeftX = cx - halfW - 0.34f;
        float nsRightX = cx + halfW + 0.34f;
        float nsZ = cz - halfL + 0.26f;
        SceneBuilder::appendBox(buf, nsLeftX,  floorY + 0.26f, nsZ, 0.24f, 0.26f, 0.24f, 1.5f);
        SceneBuilder::appendBox(buf, nsRightX, floorY + 0.26f, nsZ, 0.24f, 0.26f, 0.24f, 1.5f);
        SceneBuilder::endBatch(buf);

        // 2. Mattress, two pillows & folded blanket
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, true);
        // Thick mattress
        SceneBuilder::appendBox(buf, cx, floorY + 0.34f, cz, halfW - 0.04f, 0.11f, halfL - 0.06f, 1.4f);
        // Folded blanket across lower half of mattress
        SceneBuilder::appendBox(buf, cx, floorY + 0.465f, cz + 0.32f, halfW - 0.02f, 0.025f, 0.62f, 1.4f);
        // Left & right pillows
        SceneBuilder::appendBox(buf, cx - 0.38f, floorY + 0.49f, cz - halfL + 0.28f, 0.28f, 0.055f, 0.18f, 2.0f);
        SceneBuilder::appendBox(buf, cx + 0.38f, floorY + 0.49f, cz - halfL + 0.28f, 0.28f, 0.055f, 0.18f, 2.0f);
        SceneBuilder::endBatch(buf);

        SceneBuilder::addColliderFromCenter(buf, cx, cz, halfW + 0.58f, halfL + 0.05f, floorY, floorY + 1.0f);
    }
};

} // namespace street21

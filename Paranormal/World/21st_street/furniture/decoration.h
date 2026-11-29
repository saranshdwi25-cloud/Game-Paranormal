#pragma once
#include "../scene_builder.h"

namespace street21 {

// Utility/Laundry room appliances + woven rugs, wall frames, curtains & household clutter
class DecorationBuilder {
public:
    static void build(SceneGeometryBuffer& buf, float floorY) {
        // 1. Laundry & Utility Room Appliances (X: [+6.0, +9.0], Z: [-7.5, -3.2])
        // Washing Machine & Dryer side-by-side along North wall (Z = -6.95)
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, true);
        SceneBuilder::appendBox(buf, 6.85f, floorY + 0.44f, -6.95f, 0.32f, 0.44f, 0.32f, 1.4f); // Washer
        SceneBuilder::appendBox(buf, 7.65f, floorY + 0.44f, -6.95f, 0.32f, 0.44f, 0.32f, 1.4f); // Dryer
        // Woven area rugs in Living Room, Foyer & Guest Bedroom
        SceneBuilder::appendBox(buf, -5.4f, floorY + 0.004f,  4.0f, 1.85f, 0.004f, 1.45f, 0.8f);
        SceneBuilder::appendBox(buf,  0.0f, floorY + 0.004f,  5.8f, 1.05f, 0.004f, 0.85f, 0.8f);
        SceneBuilder::appendBox(buf, -5.4f, floorY + 0.004f, -5.3f, 1.45f, 0.004f, 1.15f, 0.8f);
        SceneBuilder::endBatch(buf);

        // Washer/Dryer circular glass/metal drum doors + Utility storage rack
        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, true);
        SceneBuilder::appendBox(buf, 6.85f, floorY + 0.46f, -6.61f, 0.16f, 0.16f, 0.02f, 3.0f);
        SceneBuilder::appendBox(buf, 7.65f, floorY + 0.46f, -6.61f, 0.16f, 0.16f, 0.02f, 3.0f);
        // Metal storage shelving rack in Utility Room (X = +8.55, Z = -5.45)
        SceneBuilder::appendBox(buf, 8.55f, floorY + 0.85f, -5.45f, 0.24f, 0.85f, 0.55f, 1.5f);
        SceneBuilder::endBatch(buf);

        // Laundry basket, cardboard storage boxes & wall picture frames
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        SceneBuilder::appendBox(buf, 8.35f, floorY + 0.22f, -6.85f, 0.22f, 0.22f, 0.20f, 2.0f); // Laundry hamper
        SceneBuilder::appendBox(buf, 8.55f, floorY + 1.15f, -5.35f, 0.18f, 0.14f, 0.22f, 2.0f); // Storage crate
        // Framed wall pictures in Living Room & Hallway
        SceneBuilder::appendBox(buf, -8.84f, floorY + 1.65f,  4.0f, 0.02f, 0.42f, 0.58f, 2.0f);
        SceneBuilder::appendBox(buf, -1.88f, floorY + 1.65f, -3.2f, 0.02f, 0.36f, 0.46f, 2.0f);
        SceneBuilder::endBatch(buf);

        SceneBuilder::addCollider(buf, 6.48f, 8.05f, -7.32f, -6.58f, floorY, floorY + 0.95f);
        SceneBuilder::addColliderFromCenter(buf, 8.55f, -5.45f, 0.28f, 0.58f, floorY, floorY + 1.80f);
    }
};

} // namespace street21

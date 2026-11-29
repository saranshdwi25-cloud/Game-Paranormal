#pragma once
#include "../scene_builder.h"

namespace street21 {

// Bathroom fixtures inside Bathroom (X: [+2.0, +6.0], Z: [-7.5, -3.2]):
// - Porcelain Toilet (tank, bowl, seat)
// - Vanity Cabinet, Washbasin & Framed Mirror
// - Walk-in Shower Stall / Bathtub & Towel Rack
class BathroomBuilder {
public:
    static void build(SceneGeometryBuffer& buf, float floorY) {
        // 1. Vanity Cabinet & Towel Bar Timber Trim
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        // Vanity cabinet along West bathroom wall (X = +2.42, Z = -4.25)
        SceneBuilder::appendBox(buf, 2.42f, floorY + 0.38f, -4.25f, 0.26f, 0.38f, 0.48f, 1.4f);
        // Mirror frame above vanity
        SceneBuilder::appendBox(buf, 2.12f, floorY + 1.48f, -4.25f, 0.02f, 0.42f, 0.38f, 2.0f);
        SceneBuilder::endBatch(buf);

        // 2. Porcelain Toilet, Washbasin & Bathtub
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, true);
        // Washbasin counter & raised sink rim
        SceneBuilder::appendBox(buf, 2.42f, floorY + 0.78f, -4.25f, 0.28f, 0.03f, 0.50f, 1.6f);

        // Toilet along North wall (X = +3.35, Z = -7.05)
        SceneBuilder::appendBox(buf, 3.35f, floorY + 0.20f, -6.95f, 0.18f, 0.20f, 0.24f, 2.0f); // Pedestal & bowl
        SceneBuilder::appendBox(buf, 3.35f, floorY + 0.42f, -6.92f, 0.20f, 0.025f, 0.23f, 2.0f); // Seat rim
        SceneBuilder::appendBox(buf, 3.35f, floorY + 0.62f, -7.24f, 0.21f, 0.22f, 0.10f, 2.0f); // Cistern tank

        // Bathtub along East bathroom wall (X = +5.38, Z = -5.45)
        SceneBuilder::appendBox(buf, 5.38f, floorY + 0.28f, -5.45f, 0.42f, 0.28f, 0.88f, 1.2f);
        SceneBuilder::endBatch(buf);

        // 3. Faucets, Shower Head, Towel Rack & Reflective Mirror Pane
        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, true);
        // Vanity faucet & mirror glass
        SceneBuilder::appendBox(buf, 2.24f, floorY + 0.88f, -4.25f, 0.04f, 0.07f, 0.02f, 3.0f);
        SceneBuilder::appendBox(buf, 2.135f, floorY + 1.48f, -4.25f, 0.01f, 0.36f, 0.32f, 3.0f);
        // Shower riser & showerhead above tub
        SceneBuilder::appendBox(buf, 5.78f, floorY + 1.25f, -4.70f, 0.015f, 0.75f, 0.015f, 3.0f);
        SceneBuilder::appendBox(buf, 5.62f, floorY + 1.96f, -4.70f, 0.14f, 0.02f, 0.05f, 3.0f);
        // Wall towel rack
        SceneBuilder::appendBox(buf, 4.15f, floorY + 1.15f, -7.32f, 0.28f, 0.015f, 0.04f, 3.0f);
        SceneBuilder::endBatch(buf);

        // Bathroom fixture colliders
        SceneBuilder::addColliderFromCenter(buf, 2.42f, -4.25f, 0.30f, 0.52f, floorY, floorY + 1.0f);
        SceneBuilder::addColliderFromCenter(buf, 3.35f, -7.02f, 0.24f, 0.34f, floorY, floorY + 0.9f);
        SceneBuilder::addColliderFromCenter(buf, 5.38f, -5.45f, 0.45f, 0.90f, floorY, floorY + 0.7f);
    }
};

} // namespace street21

#pragma once
#include "../scene_builder.h"

namespace street21 {

// Detailed Kitchen Assembly along East wall (X = +8.55, Z from -2.9 to +1.2):
// - Lower base cabinets + stone countertop
// - Upper wall-mounted cabinets
// - Sink basin + gooseneck metallic faucet
// - 4-burner Stove & Oven with metallic grates and handle
// - Two-door Refrigerator
// - Kitchen utensils: stacked plates, bowls, mugs, cooking pot, frying pan, knife block & cutlery
class KitchenBuilder {
public:
    static void build(SceneGeometryBuffer& buf, float floorY) {
        const float wallX = 8.88f; // Inner face of East wall (9.0 - 0.12)
        const float counterX = 8.54f; // Countertop center X (depth 0.68m -> X in [8.20, 8.88])
        const float counterTopY = floorY + 0.90f;

        // 1. Lower Wooden Base Cabinets & Upper Wall Cabinets
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        // Lower cabinets (Z from -1.95 to +1.15)
        SceneBuilder::appendBox(buf, counterX, floorY + 0.43f, -0.40f, 0.32f, 0.43f, 1.55f, 1.2f);
        // Upper wall cabinets (Y from floorY+1.55 to floorY+2.25)
        SceneBuilder::appendBox(buf, wallX - 0.18f, floorY + 1.90f, -0.40f, 0.18f, 0.35f, 1.55f, 1.2f);
        // Cutting board & wooden knife block on counter
        SceneBuilder::appendBox(buf, counterX - 0.04f, counterTopY + 0.015f, 0.55f, 0.16f, 0.015f, 0.22f, 2.5f);
        SceneBuilder::appendBox(buf, counterX + 0.14f, counterTopY + 0.09f,  0.85f, 0.07f, 0.09f, 0.06f, 3.0f);
        SceneBuilder::endBatch(buf);

        // 2. Stone Countertop, Refrigerator Body & Ceramic Plates/Bowls/Cups
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, true);
        // Countertop slab split around sink basin (Z = -0.35)
        SceneBuilder::appendBox(buf, counterX, counterTopY - 0.02f,  0.48f, 0.35f, 0.02f, 0.68f, 1.4f);
        SceneBuilder::appendBox(buf, counterX, counterTopY - 0.02f, -1.28f, 0.35f, 0.02f, 0.68f, 1.4f);
        SceneBuilder::appendBox(buf, counterX + 0.22f, counterTopY - 0.02f, -0.40f, 0.13f, 0.02f, 0.22f, 1.4f);
        SceneBuilder::appendBox(buf, counterX - 0.24f, counterTopY - 0.02f, -0.40f, 0.11f, 0.02f, 0.22f, 1.4f);

        // Refrigerator at North end of kitchen run (Z = -2.45)
        SceneBuilder::appendBox(buf, counterX - 0.02f, floorY + 0.92f, -2.45f, 0.36f, 0.92f, 0.42f, 1.0f);

        // Ceramic Plates (stacked), Bowls & Mugs on counter & dining table
        // Stack of 4 plates on counter (Z = +0.20)
        for (int p = 0; p < 4; ++p) {
            float py = counterTopY + 0.008f + static_cast<float>(p) * 0.016f;
            float r = 0.12f - static_cast<float>(p) * 0.004f;
            SceneBuilder::appendBox(buf, counterX - 0.04f, py, 0.20f, r, 0.007f, r, 3.0f);
        }
        // 2 Ceramic bowls (Z = -0.95)
        SceneBuilder::appendBox(buf, counterX - 0.06f, counterTopY + 0.03f, -0.92f, 0.085f, 0.03f, 0.085f, 3.0f);
        SceneBuilder::appendBox(buf, counterX + 0.08f, counterTopY + 0.03f, -1.08f, 0.080f, 0.03f, 0.080f, 3.0f);
        // 2 Coffee mugs (Z = +0.92)
        SceneBuilder::appendBox(buf, counterX - 0.12f, counterTopY + 0.045f, 0.92f, 0.04f, 0.045f, 0.04f, 4.0f);
        SceneBuilder::appendBox(buf, counterX - 0.02f, counterTopY + 0.045f, 1.02f, 0.04f, 0.045f, 0.04f, 4.0f);

        // Dining table place settings (plates & cups at X = 5.5, Z = 4.5)
        SceneBuilder::appendBox(buf, 5.10f, floorY + 0.805f, 4.05f, 0.13f, 0.008f, 0.13f, 3.0f);
        SceneBuilder::appendBox(buf, 5.90f, floorY + 0.805f, 4.95f, 0.13f, 0.008f, 0.13f, 3.0f);
        SceneBuilder::appendBox(buf, 5.28f, floorY + 0.840f, 3.92f, 0.038f, 0.04f, 0.038f, 4.0f);
        SceneBuilder::endBatch(buf);

        // 3. Metallic Stove/Oven, Sink Basin, Faucet, Cooking Pot, Frying Pan, Cutlery & Fridge Handles
        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, true);
        // Sink basin & high-arc faucet (Z = -0.40)
        SceneBuilder::appendBox(buf, counterX - 0.02f, counterTopY - 0.08f, -0.40f, 0.18f, 0.06f, 0.22f, 2.5f);
        SceneBuilder::appendBox(buf, counterX + 0.22f, counterTopY + 0.13f, -0.40f, 0.015f, 0.13f, 0.015f, 3.0f);
        SceneBuilder::appendBox(buf, counterX + 0.13f, counterTopY + 0.25f, -0.40f, 0.09f, 0.015f, 0.015f, 3.0f);

        // Stove & Oven unit at South end of kitchen (Z = +1.50)
        const float stoveZ = 1.52f;
        SceneBuilder::appendBox(buf, counterX, floorY + 0.45f, stoveZ, 0.34f, 0.45f, 0.36f, 1.5f);
        // Oven door handle & rear control backsplash
        SceneBuilder::appendBox(buf, counterX - 0.36f, floorY + 0.72f, stoveZ, 0.015f, 0.015f, 0.28f, 3.0f);
        SceneBuilder::appendBox(buf, wallX - 0.04f, floorY + 1.02f, stoveZ, 0.04f, 0.12f, 0.36f, 2.0f);

        // 4 Burner grates
        SceneBuilder::appendBox(buf, counterX - 0.14f, counterTopY + 0.01f, stoveZ - 0.16f, 0.09f, 0.01f, 0.09f, 3.0f);
        SceneBuilder::appendBox(buf, counterX + 0.14f, counterTopY + 0.01f, stoveZ - 0.16f, 0.09f, 0.01f, 0.09f, 3.0f);
        SceneBuilder::appendBox(buf, counterX - 0.14f, counterTopY + 0.01f, stoveZ + 0.16f, 0.09f, 0.01f, 0.09f, 3.0f);
        SceneBuilder::appendBox(buf, counterX + 0.14f, counterTopY + 0.01f, stoveZ + 0.16f, 0.09f, 0.01f, 0.09f, 3.0f);

        // Cooking pot with lid & handles on front-left burner
        SceneBuilder::appendBox(buf, counterX - 0.14f, counterTopY + 0.09f, stoveZ - 0.16f, 0.10f, 0.07f, 0.10f, 3.0f);
        SceneBuilder::appendBox(buf, counterX - 0.14f, counterTopY + 0.17f, stoveZ - 0.16f, 0.105f, 0.01f, 0.105f, 3.0f);

        // Frying pan with long handle on front-right burner
        SceneBuilder::appendBox(buf, counterX - 0.14f, counterTopY + 0.035f, stoveZ + 0.16f, 0.11f, 0.02f, 0.11f, 3.0f);
        SceneBuilder::appendBox(buf, counterX - 0.32f, counterTopY + 0.045f, stoveZ + 0.16f, 0.10f, 0.012f, 0.016f, 3.0f);

        // Refrigerator door handles & cutlery on dining table
        SceneBuilder::appendBox(buf, counterX - 0.40f, floorY + 1.15f, -2.12f, 0.015f, 0.18f, 0.015f, 3.0f);
        SceneBuilder::appendBox(buf, counterX - 0.40f, floorY + 0.55f, -2.12f, 0.015f, 0.14f, 0.015f, 3.0f);
        SceneBuilder::appendBox(buf, 4.92f, floorY + 0.802f, 4.05f, 0.01f, 0.004f, 0.09f, 4.0f);
        SceneBuilder::appendBox(buf, 5.28f, floorY + 0.802f, 4.05f, 0.01f, 0.004f, 0.09f, 4.0f);
        SceneBuilder::endBatch(buf);

        // Unified collider along East kitchen wall
        SceneBuilder::addCollider(buf, 8.15f, 8.92f, -2.92f, 1.92f, floorY, floorY + 2.0f);
    }
};

} // namespace street21

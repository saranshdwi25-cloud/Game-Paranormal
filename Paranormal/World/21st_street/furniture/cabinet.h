#pragma once
#include "../scene_builder.h"

namespace street21 {

class CabinetBuilder {
public:
    // Tall bedroom wardrobe with recessed double-door trim & metal handles
    static void buildWardrobe(SceneGeometryBuffer& buf, float cx, float floorY, float cz, float hx, float hz) {
        const float hh = 0.98f; // 1.96m tall
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        SceneBuilder::appendBox(buf, cx, floorY + hh, cz, hx, hh, hz, 1.1f);
        // Crown molding top
        SceneBuilder::appendBox(buf, cx, floorY + hh * 2.0f + 0.03f, cz, hx + 0.03f, 0.03f, hz + 0.03f, 1.2f);
        SceneBuilder::endBatch(buf);

        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, true);
        SceneBuilder::appendBox(buf, cx + hx + 0.015f, floorY + 1.05f, cz - 0.08f, 0.015f, 0.06f, 0.015f, 3.0f);
        SceneBuilder::appendBox(buf, cx + hx + 0.015f, floorY + 1.05f, cz + 0.08f, 0.015f, 0.06f, 0.015f, 3.0f);
        SceneBuilder::endBatch(buf);

        SceneBuilder::addColliderFromCenter(buf, cx, cz, hx + 0.04f, hz + 0.04f, floorY, floorY + hh * 2.0f);
    }

    // Open multi-shelf bookcase with stacked books
    static void buildBookshelf(SceneGeometryBuffer& buf, float cx, float floorY, float cz, float hx, float hz) {
        const float hh = 0.92f;
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        // Back panel & side uprights
        SceneBuilder::appendBox(buf, cx - hx + 0.02f, floorY + hh, cz, 0.02f, hh, hz, 1.2f);
        SceneBuilder::appendBox(buf, cx, floorY + hh, cz - hz + 0.02f, hx, hh, 0.02f, 1.2f);
        SceneBuilder::appendBox(buf, cx, floorY + hh, cz + hz - 0.02f, hx, hh, 0.02f, 1.2f);
        // 5 horizontal shelves
        for (int s = 0; s < 5; ++s) {
            float sy = floorY + 0.08f + static_cast<float>(s) * 0.42f;
            SceneBuilder::appendBox(buf, cx, sy, cz, hx, 0.018f, hz, 1.4f);
        }
        SceneBuilder::endBatch(buf);

        // Book clusters on shelves
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, true);
        for (int s = 1; s <= 3; ++s) {
            float sy = floorY + 0.08f + static_cast<float>(s) * 0.42f + 0.13f;
            SceneBuilder::appendBox(buf, cx + 0.02f, sy, cz - 0.18f, 0.12f, 0.11f, 0.22f, 2.5f);
            SceneBuilder::appendBox(buf, cx + 0.02f, sy - 0.01f, cz + 0.24f, 0.11f, 0.10f, 0.16f, 2.5f);
        }
        SceneBuilder::endBatch(buf);

        SceneBuilder::addColliderFromCenter(buf, cx, cz, hx + 0.03f, hz + 0.03f, floorY, floorY + hh * 2.0f);
    }

    // Living room TV console + widescreen television
    static void buildTVCabinet(SceneGeometryBuffer& buf, float cx, float floorY, float cz) {
        const float hx = 0.26f;
        const float hz = 0.85f;
        const float standTopY = floorY + 0.56f;

        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        SceneBuilder::appendBox(buf, cx, floorY + 0.28f, cz, hx, 0.28f, hz, 1.3f);
        SceneBuilder::endBatch(buf);

        // Television bezel, pedestal & dark screen
        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, true);
        SceneBuilder::appendBox(buf, cx, standTopY + 0.04f, cz, 0.08f, 0.04f, 0.24f, 2.0f);
        SceneBuilder::appendBox(buf, cx, standTopY + 0.44f, cz, 0.03f, 0.36f, 0.64f, 2.0f);
        SceneBuilder::endBatch(buf);

        SceneBuilder::addColliderFromCenter(buf, cx, cz, hx + 0.04f, hz + 0.04f, floorY, standTopY + 0.85f);
    }
};

} // namespace street21

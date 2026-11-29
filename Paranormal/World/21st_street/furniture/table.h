#pragma once
#include "../scene_builder.h"

namespace street21 {

class TableBuilder {
public:
    static void buildCoffeeTable(SceneGeometryBuffer& buf, float cx, float floorY, float cz) {
        const float hx = 0.42f;
        const float hz = 0.68f;
        const float topY = floorY + 0.42f;

        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        // Tabletop & lower magazine shelf
        SceneBuilder::appendBox(buf, cx, topY, cz, hx, 0.025f, hz, 1.5f);
        SceneBuilder::appendBox(buf, cx, floorY + 0.16f, cz, hx - 0.06f, 0.015f, hz - 0.08f, 1.5f);
        // 4 legs
        float lx = hx - 0.06f;
        float lz = hz - 0.06f;
        SceneBuilder::appendBox(buf, cx - lx, floorY + 0.20f, cz - lz, 0.03f, 0.20f, 0.03f, 2.0f);
        SceneBuilder::appendBox(buf, cx + lx, floorY + 0.20f, cz - lz, 0.03f, 0.20f, 0.03f, 2.0f);
        SceneBuilder::appendBox(buf, cx - lx, floorY + 0.20f, cz + lz, 0.03f, 0.20f, 0.03f, 2.0f);
        SceneBuilder::appendBox(buf, cx + lx, floorY + 0.20f, cz + lz, 0.03f, 0.20f, 0.03f, 2.0f);
        SceneBuilder::endBatch(buf);

        SceneBuilder::addColliderFromCenter(buf, cx, cz, hx + 0.03f, hz + 0.03f, floorY, topY + 0.05f);
    }

    static void buildDiningTable(SceneGeometryBuffer& buf, float cx, float floorY, float cz) {
        const float hx = 0.85f;
        const float hz = 1.25f;
        const float topY = floorY + 0.76f;

        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        SceneBuilder::appendBox(buf, cx, topY, cz, hx, 0.035f, hz, 1.2f);
        // Apron frame
        SceneBuilder::appendBox(buf, cx, topY - 0.07f, cz, hx - 0.08f, 0.045f, hz - 0.08f, 1.2f);
        // 4 sturdy legs
        float lx = hx - 0.09f;
        float lz = hz - 0.09f;
        SceneBuilder::appendBox(buf, cx - lx, floorY + 0.37f, cz - lz, 0.045f, 0.37f, 0.045f, 2.0f);
        SceneBuilder::appendBox(buf, cx + lx, floorY + 0.37f, cz - lz, 0.045f, 0.37f, 0.045f, 2.0f);
        SceneBuilder::appendBox(buf, cx - lx, floorY + 0.37f, cz + lz, 0.045f, 0.37f, 0.045f, 2.0f);
        SceneBuilder::appendBox(buf, cx + lx, floorY + 0.37f, cz + lz, 0.045f, 0.37f, 0.045f, 2.0f);
        SceneBuilder::endBatch(buf);

        SceneBuilder::addColliderFromCenter(buf, cx, cz, hx + 0.04f, hz + 0.04f, floorY, topY + 0.05f);
    }

    static void buildStudyDesk(SceneGeometryBuffer& buf, float cx, float floorY, float cz) {
        const float hx = 0.72f;
        const float hz = 0.38f;
        const float topY = floorY + 0.75f;

        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);
        SceneBuilder::appendBox(buf, cx, topY, cz, hx, 0.03f, hz, 1.4f);
        // Side drawer pedestal + left panel legs
        SceneBuilder::appendBox(buf, cx + hx - 0.22f, floorY + 0.37f, cz, 0.20f, 0.37f, hz - 0.02f, 1.4f);
        SceneBuilder::appendBox(buf, cx - hx + 0.05f, floorY + 0.37f, cz - hz + 0.05f, 0.035f, 0.37f, 0.035f, 2.0f);
        SceneBuilder::appendBox(buf, cx - hx + 0.05f, floorY + 0.37f, cz + hz - 0.05f, 0.035f, 0.37f, 0.035f, 2.0f);
        SceneBuilder::endBatch(buf);

        SceneBuilder::addColliderFromCenter(buf, cx, cz, hx + 0.04f, hz + 0.04f, floorY, topY + 0.05f);
    }
};

} // namespace street21

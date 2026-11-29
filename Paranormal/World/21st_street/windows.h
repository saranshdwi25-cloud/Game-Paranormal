#pragma once
#include "location_config.h"
#include "scene_builder.h"

namespace street21 {

class WindowsBuilder {
private:
    static void appendFramedWindowX(
        SceneGeometryBuffer& buf,
        float cx, float cy, float cz,
        float width, float height
    ) {
        float hw = width * 0.5f;
        float hh = height * 0.5f;
        float frameT = 0.05f;
        float frameD = 0.14f;

        SceneBuilder::appendBox(buf, cx, cy - hh - 0.02f, cz, hw + 0.06f, 0.03f, frameD * 0.65f, 1.5f);
        SceneBuilder::appendBox(buf, cx, cy + hh, cz, hw + 0.04f, frameT * 0.5f, frameD * 0.5f, 1.5f);
        SceneBuilder::appendBox(buf, cx - hw, cy, cz, frameT * 0.5f, hh, frameD * 0.5f, 1.5f);
        SceneBuilder::appendBox(buf, cx + hw, cy, cz, frameT * 0.5f, hh, frameD * 0.5f, 1.5f);
        SceneBuilder::appendBox(buf, cx, cy, cz, frameT * 0.35f, hh, frameD * 0.4f, 1.5f);
        SceneBuilder::appendBox(buf, cx, cy, cz, hw, frameT * 0.35f, frameD * 0.4f, 1.5f);
    }

    static void appendFramedWindowZ(
        SceneGeometryBuffer& buf,
        float cx, float cy, float cz,
        float depth, float height
    ) {
        float hd = depth * 0.5f;
        float hh = height * 0.5f;
        float frameT = 0.05f;
        float frameW = 0.14f;

        SceneBuilder::appendBox(buf, cx, cy - hh - 0.02f, cz, frameW * 0.65f, 0.03f, hd + 0.06f, 1.5f);
        SceneBuilder::appendBox(buf, cx, cy + hh, cz, frameW * 0.5f, frameT * 0.5f, hd + 0.04f, 1.5f);
        SceneBuilder::appendBox(buf, cx, cy, cz - hd, frameW * 0.5f, hh, frameT * 0.5f, 1.5f);
        SceneBuilder::appendBox(buf, cx, cy, cz + hd, frameW * 0.5f, hh, frameT * 0.5f, 1.5f);
        SceneBuilder::appendBox(buf, cx, cy, cz, frameW * 0.4f, hh, frameT * 0.35f, 1.5f);
    }

public:
    static void build(SceneGeometryBuffer& buf, const LocationConfig& cfg) {
        const float winCenterY = cfg.floorTopY + 1.55f;
        const float winW = 1.36f;
        const float winH = 1.18f;

        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);

        // Front South windows (Z = +7.5)
        appendFramedWindowX(buf, -5.70f, winCenterY, cfg.houseMaxZ, winW, winH);
        appendFramedWindowX(buf, -3.50f, winCenterY, cfg.houseMaxZ, winW, winH);
        appendFramedWindowX(buf,  4.10f, winCenterY, cfg.houseMaxZ, winW, winH);
        appendFramedWindowX(buf,  6.70f, winCenterY, cfg.houseMaxZ, winW, winH);

        // Rear North windows (Z = -7.5)
        appendFramedWindowX(buf, -5.70f, winCenterY, cfg.houseMinZ, winW, winH);
        appendFramedWindowX(buf,  3.90f, cfg.floorTopY + 1.75f, cfg.houseMinZ, 1.16f, 0.78f);

        // West Left windows (X = -9.0)
        appendFramedWindowZ(buf, cfg.houseMinX, winCenterY,  4.10f, winW, winH);
        appendFramedWindowZ(buf, cfg.houseMinX, winCenterY, -1.35f, 1.26f, winH);
        appendFramedWindowZ(buf, cfg.houseMinX, winCenterY, -5.25f, 1.26f, winH);

        // East Right windows (X = +9.0)
        appendFramedWindowZ(buf, cfg.houseMaxX, winCenterY,  4.50f, winW, winH);
        appendFramedWindowZ(buf, cfg.houseMaxX, cfg.floorTopY + 1.65f, -0.40f, 1.16f, 0.98f);

        SceneBuilder::endBatch(buf);

        // Draped interior curtains flanking main front & bedroom windows
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, false);
        const float curtainZs[2] = {cfg.houseMaxZ - 0.16f, cfg.houseMinZ + 0.16f};
        const float frontWinXs[4] = {-5.70f, -3.50f, 4.10f, 6.70f};
        for (int i = 0; i < 4; ++i) {
            SceneBuilder::appendBox(buf, frontWinXs[i] - 0.66f, winCenterY, curtainZs[0], 0.12f, 0.72f, 0.03f, 2.0f);
            SceneBuilder::appendBox(buf, frontWinXs[i] + 0.66f, winCenterY, curtainZs[0], 0.12f, 0.72f, 0.03f, 2.0f);
        }
        SceneBuilder::appendBox(buf, -6.36f, winCenterY, curtainZs[1], 0.12f, 0.72f, 0.03f, 2.0f);
        SceneBuilder::appendBox(buf, -5.04f, winCenterY, curtainZs[1], 0.12f, 0.72f, 0.03f, 2.0f);
        SceneBuilder::endBatch(buf);
    }
};

} // namespace street21

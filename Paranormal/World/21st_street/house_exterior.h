#pragma once
#include "location_config.h"
#include "scene_builder.h"

namespace street21 {

class HouseExteriorBuilder {
public:
    static void build(SceneGeometryBuffer& buf, const LocationConfig& cfg) {
        const float minX = cfg.houseMinX; // -9.0
        const float maxX = cfg.houseMaxX; // +9.0
        const float minZ = cfg.houseMinZ; // -7.5
        const float maxZ = cfg.houseMaxZ; // +7.5
        const float wt   = cfg.wallThickness; // 0.24
        const float wh   = cfg.wallHeight;    // 3.15
        const float fy   = cfg.floorTopY;     // 0.22

        // 1. Foundation Slab, Covered Porch, Entry Steps & Multi-Tier Roof
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, true);

        SceneBuilder::appendHorizontalSlab(buf, minX - 0.16f, maxX + 0.16f, minZ - 0.16f, maxZ + 0.16f, fy, 0.26f, 9, 8, 0.45f);

        // Front porch deck & wide entry steps
        SceneBuilder::appendHorizontalSlab(buf, cfg.porchMinX, cfg.porchMaxX, cfg.porchMinZ, cfg.porchMaxZ, cfg.porchTopY, 0.26f, 4, 2, 0.5f);
        SceneBuilder::appendBox(buf, 0.0f, 0.08f, cfg.porchMaxZ + 0.22f, 1.45f, 0.08f, 0.22f, 0.6f);
        SceneBuilder::appendBox(buf, 0.0f, 0.04f, cfg.porchMaxZ + 0.55f, 1.55f, 0.04f, 0.20f, 0.6f);

        // Porch columns
        float colY = (cfg.porchTopY + fy + wh) * 0.5f;
        float colHH = (wh - 0.15f) * 0.5f;
        SceneBuilder::appendBox(buf, cfg.porchMinX + 0.18f, colY, cfg.porchMaxZ - 0.18f, 0.12f, colHH, 0.12f, 0.8f);
        SceneBuilder::appendBox(buf, cfg.porchMaxX - 0.18f, colY, cfg.porchMaxZ - 0.18f, 0.12f, colHH, 0.12f, 0.8f);
        SceneBuilder::addColliderFromCenter(buf, cfg.porchMinX + 0.18f, cfg.porchMaxZ - 0.18f, 0.16f, 0.16f, 0.0f, wh + fy);
        SceneBuilder::addColliderFromCenter(buf, cfg.porchMaxX - 0.18f, cfg.porchMaxZ - 0.18f, 0.16f, 0.16f, 0.0f, wh + fy);

        // Roof overhang, ceiling deck & upper roof tier (y = fy + wh = 3.37)
        float roofBaseY = fy + wh;
        SceneBuilder::appendHorizontalSlab(buf, minX - 0.48f, maxX + 0.48f, minZ - 0.48f, maxZ + 0.48f, roofBaseY + 0.20f, 0.22f, 9, 8, 0.45f);
        SceneBuilder::appendHorizontalSlab(buf, minX - 0.10f, maxX + 0.10f, minZ - 0.10f, maxZ + 0.10f, roofBaseY + 0.62f, 0.42f, 6, 5, 0.45f);
        SceneBuilder::appendHorizontalSlab(buf, cfg.porchMinX - 0.25f, cfg.porchMaxX + 0.25f, cfg.porchMinZ, cfg.porchMaxZ + 0.25f, roofBaseY - 0.10f, 0.14f, 3, 2, 0.5f);

        SceneBuilder::endBatch(buf);

        // 2. Exterior Timber Siding Walls with Real Doorway & Window Openings
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, true);

        const float yBot = fy;
        const float yTop = fy + wh;
        const float sillH = 0.95f;
        const float headH = 2.15f;

        // --- SOUTH FRONT WALL (Z = +7.5) ---
        // Living room windows at X in [-6.4, -5.0] and [-4.2, -2.8]; Front Door at X in [-0.65, +0.65]; Dining windows at X in [+3.4, +4.8] and [+6.0, +7.4]
        SceneBuilder::appendWallX(buf, minX, -6.40f, maxZ, wt, yBot, yTop, true);
        SceneBuilder::appendWindowWallX(buf, -6.40f, -5.00f, maxZ, wt, yBot, wh, sillH, headH);
        SceneBuilder::appendWallX(buf, -5.00f, -4.20f, maxZ, wt, yBot, yTop, true);
        SceneBuilder::appendWindowWallX(buf, -4.20f, -2.80f, maxZ, wt, yBot, wh, sillH, headH);
        SceneBuilder::appendWallX(buf, -2.80f, -0.65f, maxZ, wt, yBot, yTop, true);

        // Front door lintel (X in [-0.65, +0.65], Y from fy+2.28 to fy+3.15)
        SceneBuilder::appendWallX(buf, -0.65f, 0.65f, maxZ, wt, yBot + cfg.frontDoorHeight, yTop, false);

        SceneBuilder::appendWallX(buf,  0.65f,  3.40f, maxZ, wt, yBot, yTop, true);
        SceneBuilder::appendWindowWallX(buf,  3.40f,  4.80f, maxZ, wt, yBot, wh, sillH, headH);
        SceneBuilder::appendWallX(buf,  4.80f,  6.00f, maxZ, wt, yBot, yTop, true);
        SceneBuilder::appendWindowWallX(buf,  6.00f,  7.40f, maxZ, wt, yBot, wh, sillH, headH);
        SceneBuilder::appendWallX(buf,  7.40f,  maxX,  maxZ, wt, yBot, yTop, true);

        // --- NORTH REAR WALL (Z = -7.5) ---
        SceneBuilder::appendWallX(buf, minX, -6.40f, minZ, wt, yBot, yTop, true);
        SceneBuilder::appendWindowWallX(buf, -6.40f, -5.00f, minZ, wt, yBot, wh, sillH, headH); // Guest Bedroom window
        SceneBuilder::appendWallX(buf, -5.00f,  3.30f, minZ, wt, yBot, yTop, true);
        SceneBuilder::appendWindowWallX(buf,  3.30f,  4.50f, minZ, wt, yBot, wh, 1.35f, 2.15f); // Bathroom frosted window
        SceneBuilder::appendWallX(buf,  4.50f,  maxX,  minZ, wt, yBot, yTop, true);

        // --- WEST LEFT WALL (X = -9.0) ---
        SceneBuilder::appendWallZ(buf,  4.80f, maxZ, minX, wt, yBot, yTop, true);
        SceneBuilder::appendWindowWallZ(buf,  3.40f,  4.80f, minX, wt, yBot, wh, sillH, headH); // Living room side window
        SceneBuilder::appendWallZ(buf, -0.70f,  3.40f, minX, wt, yBot, yTop, true);
        SceneBuilder::appendWindowWallZ(buf, -2.00f, -0.70f, minX, wt, yBot, wh, sillH, headH); // Study window
        SceneBuilder::appendWallZ(buf, -4.60f, -2.00f, minX, wt, yBot, yTop, true);
        SceneBuilder::appendWindowWallZ(buf, -5.90f, -4.60f, minX, wt, yBot, wh, sillH, headH); // Bedroom side window
        SceneBuilder::appendWallZ(buf, minZ,   -5.90f, minX, wt, yBot, yTop, true);

        // --- EAST RIGHT WALL (X = +9.0) ---
        SceneBuilder::appendWallZ(buf,  5.20f, maxZ, maxX, wt, yBot, yTop, true);
        SceneBuilder::appendWindowWallZ(buf,  3.80f,  5.20f, maxX, wt, yBot, wh, sillH, headH); // Dining side window
        SceneBuilder::appendWallZ(buf,  0.20f,  3.80f, maxX, wt, yBot, yTop, true);
        SceneBuilder::appendWindowWallZ(buf, -1.00f,  0.20f, maxX, wt, yBot, wh, 1.15f, 2.15f); // Kitchen sink window
        SceneBuilder::appendWallZ(buf, minZ,   -1.00f, maxX, wt, yBot, yTop, true);

        SceneBuilder::endBatch(buf);
    }
};

} // namespace street21

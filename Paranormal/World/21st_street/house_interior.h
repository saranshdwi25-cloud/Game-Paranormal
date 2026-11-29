#pragma once
#include "location_config.h"
#include "scene_builder.h"

namespace street21 {

// Complete 9-Room Ground-Floor Interior Architecture:
// 1. Entrance Foyer:      X [-2.0, +2.0], Z [+4.2, +7.5]
// 2. Large Living Room:   X [-9.0, -2.0], Z [+0.5, +7.5]  (Doorway at X = -2.0, Z in [+5.25, +6.40])
// 3. Dining Room:         X [+2.0, +9.0], Z [+1.5, +7.5]  (Doorway at X = +2.0, Z in [+5.25, +6.40])
// 4. Kitchen:             X [+2.0, +9.0], Z [-3.2, +1.5]  (Wide archway from Dining at Z = +1.5, X in [+4.2, +6.8])
// 5. Main Hallway:        X [-2.0, +2.0], Z [-7.5, +4.2]  (Open transition from Foyer at Z = +4.2)
// 6. Study / Office:      X [-9.0, -2.0], Z [-3.2, +0.5]  (Doorway from Hallway at X = -2.0, Z in [-1.92, -0.77])
// 7. Guest Bedroom:       X [-9.0, -2.0], Z [-7.5, -3.2]  (Doorway from Hallway at X = -2.0, Z in [-5.92, -4.77])
// 8. Bathroom:            X [+2.0, +6.0], Z [-7.5, -3.2]  (Doorway from Hallway at X = +2.0, Z in [-5.92, -4.77])
// 9. Laundry & Utility:   X [+6.0, +9.0], Z [-7.5, -3.2]  (Doorway from Kitchen at Z = -3.2, X in [+6.85, +8.00])
class HouseInteriorBuilder {
public:
    static void build(SceneGeometryBuffer& buf, const LocationConfig& cfg) {
        const float fy = cfg.floorTopY;               // 0.22
        const float wh = cfg.wallHeight;              // 3.15
        const float yBot = fy;
        const float yTop = fy + wh;
        const float iwt = cfg.interiorWallThickness;  // 0.16
        const float doorTopY = fy + 2.20f;

        // 1. Interior Partition Walls & Ceiling Beams
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, true);

        // --- WEST HALLWAY WALL (X = -2.0, Z from -7.5 to +7.5) ---
        // Door 1 (Living Room): Z in [+5.25, +6.40]
        // Door 2 (Study):       Z in [-1.92, -0.77]
        // Door 3 (Bedroom):     Z in [-5.92, -4.77]
        SceneBuilder::appendWallZ(buf,  6.40f,  7.42f, -2.0f, iwt, yBot, yTop, true);
        SceneBuilder::appendWallZ(buf,  5.25f,  6.40f, -2.0f, iwt, doorTopY, yTop, false); // Lintel
        SceneBuilder::appendWallZ(buf, -0.77f,  5.25f, -2.0f, iwt, yBot, yTop, true);
        SceneBuilder::appendWallZ(buf, -1.92f, -0.77f, -2.0f, iwt, doorTopY, yTop, false); // Lintel
        SceneBuilder::appendWallZ(buf, -4.77f, -1.92f, -2.0f, iwt, yBot, yTop, true);
        SceneBuilder::appendWallZ(buf, -5.92f, -4.77f, -2.0f, iwt, doorTopY, yTop, false); // Lintel
        SceneBuilder::appendWallZ(buf, -7.42f, -5.92f, -2.0f, iwt, yBot, yTop, true);

        // --- EAST HALLWAY WALL (X = +2.0, Z from -7.5 to +7.5) ---
        // Door 4 (Dining Room): Z in [+5.25, +6.40]
        // Door 5 (Bathroom):    Z in [-5.92, -4.77]
        SceneBuilder::appendWallZ(buf,  6.40f,  7.42f,  2.0f, iwt, yBot, yTop, true);
        SceneBuilder::appendWallZ(buf,  5.25f,  6.40f,  2.0f, iwt, doorTopY, yTop, false); // Lintel
        SceneBuilder::appendWallZ(buf, -4.77f,  5.25f,  2.0f, iwt, yBot, yTop, true);
        SceneBuilder::appendWallZ(buf, -5.92f, -4.77f,  2.0f, iwt, doorTopY, yTop, false); // Lintel
        SceneBuilder::appendWallZ(buf, -7.42f, -5.92f,  2.0f, iwt, yBot, yTop, true);

        // --- WEST WING ROOM DIVIDERS ---
        // Wall between Living Room and Study (Z = +0.50, X from -8.92 to -2.0)
        SceneBuilder::appendWallX(buf, -8.92f, -2.0f,  0.50f, iwt, yBot, yTop, true);
        // Wall between Study and Guest Bedroom (Z = -3.20, X from -8.92 to -2.0)
        SceneBuilder::appendWallX(buf, -8.92f, -2.0f, -3.20f, iwt, yBot, yTop, true);

        // --- EAST WING ROOM DIVIDERS ---
        // Dining-to-Kitchen Archway Wall (Z = +1.50, X from +2.0 to +8.92, open passage X in [+4.20, +6.80])
        SceneBuilder::appendWallX(buf, 2.0f, 4.20f, 1.50f, iwt, yBot, yTop, true);
        SceneBuilder::appendWallX(buf, 4.20f, 6.80f, 1.50f, iwt, fy + 2.45f, yTop, false); // Archway header
        SceneBuilder::appendWallX(buf, 6.80f, 8.92f, 1.50f, iwt, yBot, yTop, true);

        // Kitchen-to-Utility/Bathroom North Wall (Z = -3.20, X from +2.0 to +8.92)
        // Door 6 (Laundry/Utility Room): X in [+6.85, +8.00]
        SceneBuilder::appendWallX(buf, 2.0f,  6.85f, -3.20f, iwt, yBot, yTop, true);
        SceneBuilder::appendWallX(buf, 6.85f, 8.00f, -3.20f, iwt, doorTopY, yTop, false); // Lintel
        SceneBuilder::appendWallX(buf, 8.00f, 8.92f, -3.20f, iwt, yBot, yTop, true);

        // Divider between Bathroom and Laundry/Utility Room (X = +6.0, Z from -7.42 to -3.20)
        SceneBuilder::appendWallZ(buf, -7.42f, -3.20f, 6.0f, iwt, yBot, yTop, true);

        // Interior ceiling soffit beams for architectural depth
        SceneBuilder::appendBox(buf, 0.0f, yTop - 0.06f,  4.20f, 1.92f, 0.06f, 0.12f, 0.5f);
        SceneBuilder::appendBox(buf, 0.0f, yTop - 0.06f, -3.20f, 1.92f, 0.06f, 0.12f, 0.5f);

        SceneBuilder::endBatch(buf);

        // 2. Hardwood Floor Planking & Room Threshold Strips
        SceneBuilder::beginBatch(buf, WorldMaterialType::AgedTimberWood, false);
        SceneBuilder::appendBox(buf, -5.4f, fy + 0.002f,  4.0f, 3.2f, 0.002f, 3.2f, 0.7f);
        SceneBuilder::appendBox(buf,  5.4f, fy + 0.002f,  4.5f, 3.2f, 0.002f, 2.7f, 0.7f);
        SceneBuilder::appendBox(buf,  0.0f, fy + 0.002f,  0.0f, 1.8f, 0.002f, 7.2f, 0.7f);
        SceneBuilder::endBatch(buf);
    }
};

} // namespace street21

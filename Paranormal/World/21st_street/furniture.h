#pragma once
#include "location_config.h"
#include "scene_builder.h"
#include "furniture/sofa.h"
#include "furniture/bed.h"
#include "furniture/table.h"
#include "furniture/chair.h"
#include "furniture/cabinet.h"
#include "furniture/kitchen.h"
#include "furniture/bathroom.h"
#include "furniture/decoration.h"

namespace street21 {

class FurnitureBuilder {
public:
    static void build(SceneGeometryBuffer& buf, const LocationConfig& cfg) {
        const float fy = cfg.floorTopY;

        // 1. Living Room (X [-9.0, -2.0], Z [+0.5, +7.5])
        SofaBuilder::buildSofaZ(buf, -7.85f, fy, 4.0f, true);
        TableBuilder::buildCoffeeTable(buf, -6.35f, fy, 4.0f);
        CabinetBuilder::buildTVCabinet(buf, -4.45f, fy, 4.0f);
        CabinetBuilder::buildBookshelf(buf, -8.55f, fy, 1.35f, 0.24f, 0.55f);

        // 2. Dining Room (X [+2.0, +9.0], Z [+1.5, +7.5])
        TableBuilder::buildDiningTable(buf, 5.50f, fy, 4.50f);
        ChairBuilder::buildDiningChair(buf, 4.45f, fy, 4.05f, 2);
        ChairBuilder::buildDiningChair(buf, 4.45f, fy, 4.95f, 2);
        ChairBuilder::buildDiningChair(buf, 6.55f, fy, 4.05f, 3);
        ChairBuilder::buildDiningChair(buf, 6.55f, fy, 4.95f, 3);

        // 3. Kitchen (X [+2.0, +9.0], Z [-3.2, +1.5])
        KitchenBuilder::build(buf, fy);

        // 4. Study / Office (X [-9.0, -2.0], Z [-3.2, +0.5])
        TableBuilder::buildStudyDesk(buf, -6.50f, fy, -1.35f);
        ChairBuilder::buildDiningChair(buf, -5.65f, fy, -1.35f, 3);
        CabinetBuilder::buildBookshelf(buf, -8.55f, fy, -2.55f, 0.24f, 0.48f);

        // 5. Guest Bedroom (X [-9.0, -2.0], Z [-7.5, -3.2])
        BedBuilder::buildDoubleBed(buf, -5.60f, fy, -6.20f);
        CabinetBuilder::buildWardrobe(buf, -8.45f, fy, -4.15f, 0.32f, 0.72f);

        // 6. Bathroom (X [+2.0, +6.0], Z [-7.5, -3.2])
        BathroomBuilder::build(buf, fy);

        // 7. Laundry & Utility Room + General Clutter/Rugs
        DecorationBuilder::build(buf, fy);
    }
};

} // namespace street21

#pragma once
#include <vector>
#include "../scene_builder.h"
#include "electricity_system.h"

namespace street21 {

// Builds the Main Electrical Panel & 6 Individual Circuit Breakers in the Utility/Laundry Room
// Mounted on the West partition wall of the Laundry Room (X = +6.10, Z = -5.4) facing East (+X)
class CircuitBreakerPanelBuilder {
public:
    static void build(
        SceneGeometryBuffer& buf,
        std::vector<Mat4>& dynamicTransforms,
        ElectricitySystem& elec,
        const Vec3& panelCenter
    ) {
        // 1. Heavy steel electrical enclosure box & open hinged cover door
        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, true);
        // Back box
        SceneBuilder::appendBox(buf, panelCenter.x, panelCenter.y, panelCenter.z, 0.045f, 0.36f, 0.24f, 1.8f);
        // Top & bottom lips
        SceneBuilder::appendBox(buf, panelCenter.x + 0.03f, panelCenter.y + 0.36f, panelCenter.z, 0.06f, 0.015f, 0.25f, 1.8f);
        SceneBuilder::appendBox(buf, panelCenter.x + 0.03f, panelCenter.y - 0.36f, panelCenter.z, 0.06f, 0.015f, 0.25f, 1.8f);
        // Swung-open metal panel cover on North edge so breakers are clearly visible & accessible
        SceneBuilder::appendBox(buf, panelCenter.x + 0.14f, panelCenter.y, panelCenter.z - 0.24f, 0.14f, 0.35f, 0.015f, 1.8f);
        SceneBuilder::endBatch(buf);

        // 2. Interior insulated breaker bus plate & circuit label strips
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, false);
        SceneBuilder::appendBox(buf, panelCenter.x + 0.048f, panelCenter.y, panelCenter.z, 0.010f, 0.31f, 0.19f, 3.0f);
        SceneBuilder::endBatch(buf);

        // 3. Main Service Disconnect Lever (top of panel)
        Vec3 mainLeverPos(panelCenter.x + 0.068f, panelCenter.y + 0.22f, panelCenter.z);
        int mainIdx = static_cast<int>(dynamicTransforms.size());
        dynamicTransforms.push_back(Mat4::translation(mainLeverPos));

        SceneBuilder::beginBatch(buf, WorldMaterialType::LanternBeacon, false, mainIdx);
        SceneBuilder::appendBox(buf, 0.0f, 0.0f, 0.0f, 0.024f, 0.032f, 0.075f, 4.0f);
        SceneBuilder::endBatch(buf);

        elec.setMainBreakerPlacement(mainLeverPos, mainIdx);

        // 4. Six Individual Circuit Breakers (2 columns x 3 rows)
        for (int i = 0; i < 6; ++i) {
            int row = i / 2;
            int col = i % 2;
            float by = panelCenter.y + 0.06f - static_cast<float>(row) * 0.11f;
            float bz = panelCenter.z - 0.075f + static_cast<float>(col) * 0.15f;
            Vec3 breakerPos(panelCenter.x + 0.065f, by, bz);

            int bIdx = static_cast<int>(dynamicTransforms.size());
            dynamicTransforms.push_back(Mat4::translation(breakerPos));

            SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, false, bIdx);
            SceneBuilder::appendBox(buf, 0.0f, 0.0f, 0.0f, 0.022f, 0.020f, 0.042f, 4.0f);
            SceneBuilder::endBatch(buf);

            elec.configureCircuitBreaker(static_cast<CircuitID>(i), breakerPos, bIdx, true);
        }
    }
};

} // namespace street21

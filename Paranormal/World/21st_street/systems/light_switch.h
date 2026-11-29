#pragma once
#include <vector>
#include <string>
#include "../scene_builder.h"
#include "electricity_system.h"

namespace street21 {

enum class WallMountFacing {
    North = 0, // Back plate at zCenter, rocker faces -Z
    South = 1, // Back plate at zCenter, rocker faces +Z
    East  = 2, // Back plate at xCenter, rocker faces +X
    West  = 3  // Back plate at xCenter, rocker faces -X
};

class LightSwitchBuilder {
public:
    static int buildWallSwitch(
        SceneGeometryBuffer& buf,
        std::vector<Mat4>& dynamicTransforms,
        ElectricitySystem& elec,
        const std::string& label,
        CircuitID circuit,
        const Vec3& wallPos,
        WallMountFacing facing,
        bool initialOn,
        const std::vector<int>& controlledFixtureIds
    ) {
        // 1. Static switch faceplate
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, false);
        if (facing == WallMountFacing::North || facing == WallMountFacing::South) {
            SceneBuilder::appendBox(buf, wallPos.x, wallPos.y, wallPos.z, 0.055f, 0.085f, 0.012f, 4.0f);
        } else {
            SceneBuilder::appendBox(buf, wallPos.x, wallPos.y, wallPos.z, 0.012f, 0.085f, 0.055f, 4.0f);
        }
        SceneBuilder::endBatch(buf);

        // 2. Dynamic rocker toggle centered at origin (0,0,0), positioned via dynamicTransform
        int transformIdx = static_cast<int>(dynamicTransforms.size());
        dynamicTransforms.push_back(Mat4::translation(wallPos));

        Vec3 rockerPos = wallPos;
        const float offset = 0.016f;
        if (facing == WallMountFacing::South) rockerPos.z += offset;
        else if (facing == WallMountFacing::North) rockerPos.z -= offset;
        else if (facing == WallMountFacing::East) rockerPos.x += offset;
        else rockerPos.x -= offset;

        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, false, transformIdx);
        if (facing == WallMountFacing::North || facing == WallMountFacing::South) {
            SceneBuilder::appendBox(buf, 0.0f, 0.0f, 0.0f, 0.022f, 0.036f, 0.014f, 6.0f);
        } else {
            SceneBuilder::appendBox(buf, 0.0f, 0.0f, 0.0f, 0.014f, 0.036f, 0.022f, 6.0f);
        }
        SceneBuilder::endBatch(buf);

        return elec.addWallSwitch(label, circuit, rockerPos, transformIdx, initialOn, controlledFixtureIds);
    }

    static int buildCeilingFixture(
        SceneGeometryBuffer& buf,
        ElectricitySystem& elec,
        const std::string& label,
        CircuitID circuit,
        const Vec3& ceilingPos,
        const Vec3& lightColor,
        float intensity,
        float radius
    ) {
        int fixtureId = elec.addLightFixture(
            label,
            circuit,
            Vec3(ceilingPos.x, ceilingPos.y - 0.22f, ceilingPos.z),
            lightColor,
            intensity,
            radius
        );

        // Metallic canopy & downrod
        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, true);
        SceneBuilder::appendBox(buf, ceilingPos.x, ceilingPos.y - 0.02f, ceilingPos.z, 0.14f, 0.02f, 0.14f, 2.0f);
        SceneBuilder::appendBox(buf, ceilingPos.x, ceilingPos.y - 0.09f, ceilingPos.z, 0.02f, 0.07f, 0.02f, 2.0f);
        SceneBuilder::endBatch(buf);

        // Emissive glass shade/bulb linked to fixtureId
        SceneBuilder::beginBatch(buf, WorldMaterialType::LanternBeacon, false, -1, fixtureId);
        SceneBuilder::appendBox(buf, ceilingPos.x, ceilingPos.y - 0.19f, ceilingPos.z, 0.12f, 0.05f, 0.12f, 1.0f);
        SceneBuilder::endBatch(buf);

        return fixtureId;
    }

    static int buildWallLanternFixture(
        SceneGeometryBuffer& buf,
        ElectricitySystem& elec,
        const std::string& label,
        CircuitID circuit,
        const Vec3& pos,
        const Vec3& lightColor,
        float intensity,
        float radius
    ) {
        int fixtureId = elec.addLightFixture(label, circuit, pos, lightColor, intensity, radius);

        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, true);
        SceneBuilder::appendBox(buf, pos.x, pos.y + 0.13f, pos.z, 0.11f, 0.025f, 0.11f, 2.0f);
        SceneBuilder::appendBox(buf, pos.x, pos.y - 0.13f, pos.z, 0.10f, 0.020f, 0.10f, 2.0f);
        SceneBuilder::endBatch(buf);

        SceneBuilder::beginBatch(buf, WorldMaterialType::LanternBeacon, false, -1, fixtureId);
        SceneBuilder::appendBox(buf, pos.x, pos.y, pos.z, 0.07f, 0.10f, 0.07f, 1.0f);
        SceneBuilder::endBatch(buf);

        return fixtureId;
    }
};

} // namespace street21

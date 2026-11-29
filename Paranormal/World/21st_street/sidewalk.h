#pragma once
#include "location_config.h"
#include "scene_builder.h"

namespace street21 {

class SidewalkBuilder {
public:
    static void build(SceneGeometryBuffer& buf, const LocationConfig& cfg) {
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, true);

        float swMinZ = cfg.sidewalkCenterZ - cfg.sidewalkDepth * 0.5f;
        float swMaxZ = cfg.sidewalkCenterZ + cfg.sidewalkDepth * 0.5f;

        float leftEndX = cfg.drivewayCenterX - cfg.drivewayWidth * 0.5f;
        SceneBuilder::appendHorizontalSlab(
            buf,
            -42.0f, leftEndX,
            swMinZ, swMaxZ,
            cfg.sidewalkTopY, cfg.sidewalkTopY,
            20, 2, 0.55f
        );

        float rightStartX = cfg.drivewayCenterX + cfg.drivewayWidth * 0.5f;
        SceneBuilder::appendHorizontalSlab(
            buf,
            rightStartX, 42.0f,
            swMinZ, swMaxZ,
            cfg.sidewalkTopY, cfg.sidewalkTopY,
            20, 2, 0.55f
        );

        // Concrete curb along street edge
        float curbZ = cfg.roadCenterZ - cfg.roadWidth * 0.5f;
        SceneBuilder::appendBox(buf, -19.0f, 0.08f, curbZ, 23.0f, 0.08f, 0.14f, 0.6f);
        SceneBuilder::appendBox(buf,  24.6f, 0.08f, curbZ, 17.4f, 0.08f, 0.14f, 0.6f);

        // Driveway slab
        float dwHalf = cfg.drivewayWidth * 0.5f;
        SceneBuilder::appendHorizontalSlab(
            buf,
            cfg.drivewayCenterX - dwHalf,
            cfg.drivewayCenterX + dwHalf,
            cfg.drivewayZMin,
            cfg.drivewayZMax,
            0.05f, 0.06f,
            2, 4, 0.5f
        );

        // Front walk path connecting sidewalk to porch steps
        SceneBuilder::appendHorizontalSlab(
            buf,
            -0.95f, 0.95f,
            cfg.porchMaxZ, 13.4f,
            0.06f, 0.06f,
            2, 3, 0.5f
        );

        // Storm drain grate
        SceneBuilder::appendBox(buf, 8.2f, 0.03f, curbZ - 0.02f, 0.45f, 0.02f, 0.25f, 1.5f);

        SceneBuilder::endBatch(buf);
    }
};

} // namespace street21
